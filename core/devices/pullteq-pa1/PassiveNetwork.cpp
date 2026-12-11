// spec §4 S1, S2 (node list), S3: the passive EQ network between its source and load.
#include "devices/pullteq-pa1/PassiveNetwork.h"

#include "devices/pullteq-pa1/NetworkValues.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace analog::pullteq_pa1 {

namespace {

using analog::network::makeCompanion;
using analog::network::SeriesRlcValues;
using Matrix = analog::math::SquareMatrix<6>;

// Spec node names: N_IN, N_W, N_M, N_HW, N_OUT, N_X. N_C, N_L, N_HR and N_4 sit inside
// series branches, and N_SW and N_HC equal N_M and N_X with the key IN.
enum Node : int { ground = -1, input, hfBoostWiper, mainNode, hfAttenWiper, output, lfNode };
constexpr auto firstSolvedNode = static_cast<std::size_t>(hfBoostWiper);

struct BranchEnds {
    Node from;
    Node to;
};

enum Branch : std::size_t { hfBoost, hfAtten, lfAtten, lfBoost, load };

constexpr std::array<BranchEnds, networkBranchCount> branchEnds{{
    {hfBoostWiper, mainNode}, // E3 + E4 + E5
    {hfAttenWiper, lfNode},   // E9 + E10
    {mainNode, output},       // E13
    {lfNode, ground},         // E17
    {output, ground},         // S3 load capacitance
}};

// An ideal source (0 ohm) would need a different matrix; 0.1 ohm against the 10 kOhm
// it feeds changes the response by about 0.0001 dB.
constexpr double minimumSourceOhms = 0.1;
constexpr double highestPrewarpRatio = 0.45;

std::size_t index(Node node) noexcept { return static_cast<std::size_t>(node); }

void stamp(Matrix &conductances, Node a, Node b, double conductance) noexcept {
    if (a != ground)
        conductances[index(a)][index(a)] += conductance;
    if (b != ground)
        conductances[index(b)][index(b)] += conductance;
    if (a != ground && b != ground) {
        conductances[index(a)][index(b)] -= conductance;
        conductances[index(b)][index(a)] -= conductance;
    }
}

void stampResistor(Matrix &conductances, Node a, Node b, double ohms) noexcept {
    stamp(conductances, a, b, 1.0 / ohms);
}

// The trapezoidal rule moves a resonance down as it nears Nyquist. Scaling L and C by
// the same factor puts the digital peak back on the analog frequency and keeps its
// impedance, so its height is unchanged. Pass-1 measure; oversampling replaces it later.
SeriesRlcValues prewarpResonance(SeriesRlcValues resonator, double sampleRate) noexcept {
    const double resonanceHz =
        1.0 / (2.0 * std::numbers::pi * std::sqrt(resonator.henries * resonator.farads));
    const double ratio = std::min(resonanceHz / sampleRate, highestPrewarpRatio);
    const double halfAngle = std::numbers::pi * ratio;
    const double scale = halfAngle / std::tan(halfAngle);
    resonator.henries *= scale;
    resonator.farads *= scale;
    return resonator;
}

std::size_t position(int requested, std::size_t count) noexcept {
    return static_cast<std::size_t>(std::clamp(requested, 0, static_cast<int>(count) - 1));
}

// Mid-band resistances with every control at 0: N_OUT to ground, and N_M to ground.
double flatOutputShuntOhms() noexcept {
    return 1.0 / (1.0 / network_values::outputToLfNodeOhms + 1.0 / network_values::loadOhms);
}

double flatMainShuntOhms() noexcept {
    const double outputPath = network_values::lfAttenSeriesOhms + flatOutputShuntOhms();
    return 1.0 / (1.0 / network_values::hfAttenPotOhms + 1.0 / outputPath);
}

} // namespace

void PassiveNetwork::prepare(const analog::transformer::TheveninSource &source, HfTapSet tapSet,
                             double sampleRate) noexcept {
    emfGain_ = source.emfGain;
    sourceOhms_ = std::max(source.seriesOhms, minimumSourceOhms);
    tapSet_ = tapSet;
    sampleRate_ = sampleRate;
    setControls(NetworkControls{});
}

void PassiveNetwork::setControls(const NetworkControls &controls) noexcept {
    const std::size_t lf = position(controls.lfPosition, network_values::lfPositionsHz.size());
    const std::size_t hfB =
        position(controls.hfBoostPosition, network_values::hfBoostPositionsHz.size());
    const std::size_t hfA =
        position(controls.hfAttenPosition, network_values::hfAttenPositionsHz.size());
    const auto &tapHenries = tapSet_ == HfTapSet::v1Vw ? network_values::hfTapHenriesV1Vw
                                                       : network_values::hfTapHenriesV1;

    const SeriesRlcValues resonator{network_values::hfTapOhms[hfB] + controls.bandwidthOhms,
                                    tapHenries[hfB], network_values::hfBoostFarads[hfB]};
    const double samplePeriod = 1.0 / sampleRate_;
    companions_[hfBoost] = makeCompanion(prewarpResonance(resonator, sampleRate_), samplePeriod);
    companions_[hfAtten] = makeCompanion(
        {network_values::hfAttenSeriesOhms, 0.0, network_values::hfAttenFarads[hfA]}, samplePeriod);
    companions_[lfAtten] =
        makeCompanion({0.0, 0.0, network_values::lfAttenFarads[lf]}, samplePeriod);
    companions_[lfBoost] =
        makeCompanion({0.0, 0.0, network_values::lfBoostFarads[lf]}, samplePeriod);
    companions_[load] = makeCompanion({0.0, 0.0, network_values::loadFarads}, samplePeriod);

    const double boost = std::clamp(controls.hfBoostFraction, 0.0, 1.0);
    const double atten = std::clamp(controls.hfAttenFraction, 0.0, 1.0);
    const double end = network_values::potEndOhms;

    Matrix conductances{};
    stampResistor(conductances, input, ground, sourceOhms_);
    stampResistor(conductances, input, hfBoostWiper,
                  (1.0 - boost) * network_values::hfBoostPotOhms + end);
    stampResistor(conductances, hfBoostWiper, mainNode,
                  boost * network_values::hfBoostPotOhms + end);
    stampResistor(conductances, mainNode, hfAttenWiper,
                  (1.0 - atten) * network_values::hfAttenPotOhms + end);
    stampResistor(conductances, hfAttenWiper, lfNode, atten * network_values::hfAttenPotOhms + end);
    stampResistor(conductances, mainNode, output,
                  controls.lfAttenOhms + network_values::lfAttenSeriesOhms);
    stampResistor(conductances, output, lfNode, network_values::outputToLfNodeOhms);
    stampResistor(conductances, lfNode, ground, controls.lfBoostOhms + end);
    stampResistor(conductances, output, ground, network_values::loadOhms);
    for (std::size_t branch = 0; branch < networkBranchCount; ++branch)
        stamp(conductances, branchEnds[branch].from, branchEnds[branch].to,
              companions_[branch].conductance);

    // A conductance matrix with a path to ground from every node is never singular;
    // if it ever were, the previous inverse stays in use.
    (void)analog::math::invert(conductances, inverse_);
}

double PassiveNetwork::processSample(NetworkState &state, double generatorVolts) const noexcept {
    std::array<double, nodeCount> currents{};
    currents[index(input)] = emfGain_ * generatorVolts / sourceOhms_;
    for (std::size_t branch = 0; branch < networkBranchCount; ++branch) {
        const double history =
            companions_[branch].conductance * historyVolts(companions_[branch], state[branch]);
        currents[index(branchEnds[branch].from)] += history;
        if (branchEnds[branch].to != ground)
            currents[index(branchEnds[branch].to)] -= history;
    }

    // No branch ends at N_IN, so its row is not needed.
    std::array<double, nodeCount> volts{};
    for (std::size_t row = firstSolvedNode; row < nodeCount; ++row)
        for (std::size_t column = 0; column < nodeCount; ++column)
            volts[row] += inverse_[row][column] * currents[column];

    for (std::size_t branch = 0; branch < networkBranchCount; ++branch) {
        const Node to = branchEnds[branch].to;
        const double toVolts = to == ground ? 0.0 : volts[index(to)];
        advance(companions_[branch], state[branch],
                volts[index(branchEnds[branch].from)] - toVolts);
    }
    return volts[index(output)];
}

// processSample for two channels in one register pair: per lane the same operations in the same
// order (DoublePair.h), so each result is bit-identical to processSample.
void PassiveNetwork::processSamplePair(NetworkState &left, NetworkState &right, double leftVolts,
                                       double rightVolts, double &leftOut,
                                       double &rightOut) const noexcept {
    using analog::math::DoublePair;
    using analog::math::pairOf;
    using analog::math::splat;
    std::array<DoublePair, networkBranchCount> amps{};
    std::array<DoublePair, networkBranchCount> history{};
    std::array<DoublePair, nodeCount> currents{};
    for (DoublePair &current : currents)
        current = splat(0.0);
    currents[index(input)] = splat(emfGain_) * pairOf(leftVolts, rightVolts) / splat(sourceOhms_);
    for (std::size_t branch = 0; branch < networkBranchCount; ++branch) {
        const analog::network::SeriesRlcCompanion &companion = companions_[branch];
        const analog::network::SeriesRlcState &l = left[branch];
        const analog::network::SeriesRlcState &r = right[branch];
        amps[branch] = pairOf(l.amps, r.amps);
        history[branch] = pairOf(l.capacitorVolts, r.capacitorVolts) +
                          splat(companion.capacitorStep - companion.inductorStep) * amps[branch] -
                          pairOf(l.inductorVolts, r.inductorVolts);
        const DoublePair current = splat(companion.conductance) * history[branch];
        currents[index(branchEnds[branch].from)] =
            currents[index(branchEnds[branch].from)] + current;
        if (branchEnds[branch].to != ground)
            currents[index(branchEnds[branch].to)] =
                currents[index(branchEnds[branch].to)] - current;
    }

    std::array<DoublePair, nodeCount> volts{};
    for (std::size_t row = firstSolvedNode; row < nodeCount; ++row) {
        DoublePair sum = splat(0.0);
        for (std::size_t column = 0; column < nodeCount; ++column)
            sum = sum + splat(inverse_[row][column]) * currents[column];
        volts[row] = sum;
    }

    for (std::size_t branch = 0; branch < networkBranchCount; ++branch) {
        const analog::network::SeriesRlcCompanion &companion = companions_[branch];
        const Node to = branchEnds[branch].to;
        const DoublePair from = volts[index(branchEnds[branch].from)];
        const DoublePair branchVolts = to == ground ? from : from - volts[index(to)];
        const DoublePair newAmps = splat(companion.conductance) * (branchVolts - history[branch]);
        const DoublePair inductor = splat(companion.inductorStep) * (newAmps - amps[branch]) -
                                    pairOf(left[branch].inductorVolts, right[branch].inductorVolts);
        const DoublePair capacitor =
            pairOf(left[branch].capacitorVolts, right[branch].capacitorVolts) +
            splat(companion.capacitorStep) * (newAmps + amps[branch]);
        left[branch] = {analog::math::leftOf(capacitor), analog::math::leftOf(newAmps),
                        analog::math::leftOf(inductor)};
        right[branch] = {analog::math::rightOf(capacitor), analog::math::rightOf(newAmps),
                         analog::math::rightOf(inductor)};
    }
    leftOut = analog::math::leftOf(volts[index(output)]);
    rightOut = analog::math::rightOf(volts[index(output)]);
}

double PassiveNetwork::flatMidbandGain() const noexcept {
    const double outputShunt = flatOutputShuntOhms();
    const double outputPath = network_values::lfAttenSeriesOhms + outputShunt;
    const double mainShunt = flatMainShuntOhms();
    const double mainVolts = mainShunt / (sourceOhms_ + network_values::hfBoostPotOhms + mainShunt);
    return emfGain_ * mainVolts * outputShunt / outputPath;
}

double PassiveNetwork::flatInputOhms() noexcept {
    return network_values::hfBoostPotOhms + flatMainShuntOhms();
}

} // namespace analog::pullteq_pa1
