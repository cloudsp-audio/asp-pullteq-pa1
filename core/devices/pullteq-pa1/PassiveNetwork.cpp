// spec §4 S1, S2 (node list), S3: the passive EQ network between its source and load.
#include "devices/pullteq-pa1/PassiveNetwork.h"

#include "devices/pullteq-pa1/NetworkValues.h"
#include "devices/pullteq-pa1/PairChecks.h"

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

// The trapezoidal rule moves a resonance down as it nears Nyquist and narrows it. These L and C
// put the digital peak back on the analog frequency and give the reactance its analog slope
// there, so the peak keeps its width; its height is set by the resistance and is unchanged.
SeriesRlcValues prewarpResonance(SeriesRlcValues resonator, double sampleRate) noexcept {
    const double resonanceHz =
        1.0 / (2.0 * std::numbers::pi * std::sqrt(resonator.henries * resonator.farads));
    const double ratio = std::min(resonanceHz / sampleRate, highestPrewarpRatio);
    const double halfAngle = std::numbers::pi * ratio;
    const double cosine = std::cos(halfAngle);
    const double sincRatio = halfAngle / std::sin(halfAngle);
    resonator.henries *= cosine * cosine;
    resonator.farads *= sincRatio * sincRatio;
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
        {network_values::hfAttenSeriesOhms[hfA], 0.0, network_values::hfAttenFarads[hfA]},
        samplePeriod);
    companions_[lfAtten] = makeCompanion(
        {network_values::lfAttenCapOhms[lf], 0.0, network_values::lfAttenFarads[lf]}, samplePeriod);
    companions_[lfBoost] = makeCompanion(
        {network_values::lfBoostCapOhms[lf], 0.0, network_values::lfBoostFarads[lf]}, samplePeriod);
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
    updatePairValues();
}

void PassiveNetwork::updatePairValues() noexcept {
    using analog::math::splat;
    pair_.emfGain = splat(emfGain_);
    pair_.sourceOhms = splat(sourceOhms_);
    pair_.inductorStep = splat(companions_[hfBoost].inductorStep);
    pair_.boostHistoryStep =
        splat(companions_[hfBoost].capacitorStep - companions_[hfBoost].inductorStep);
    for (std::size_t branch = 0; branch < networkBranchCount; ++branch) {
        pair_.conductance[branch] = splat(companions_[branch].conductance);
        pair_.capacitorStep[branch] = splat(companions_[branch].capacitorStep);
    }
    for (std::size_t row = 0; row < solvedNodeCount; ++row)
        for (std::size_t column = 0; column < nodeCount; ++column)
            pair_.inverse[row][column] = splat(inverse_[firstSolvedNode + row][column]);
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

NetworkStatePair NetworkStatePair::load(const NetworkState &left,
                                        const NetworkState &right) noexcept {
    using analog::math::pairOf;
    NetworkStatePair pair{};
    for (std::size_t branch = 0; branch < networkBranchCount; ++branch) {
        pair.capacitorVolts[branch] =
            pairOf(left[branch].capacitorVolts, right[branch].capacitorVolts);
        pair.amps[branch] = pairOf(left[branch].amps, right[branch].amps);
    }
    pair.inductorVolts = pairOf(left[hfBoost].inductorVolts, right[hfBoost].inductorVolts);
    return pair;
}

void NetworkStatePair::store(NetworkState &left, NetworkState &right) const noexcept {
    using analog::math::leftOf;
    using analog::math::rightOf;
    for (std::size_t branch = 0; branch < networkBranchCount; ++branch) {
        left[branch] = {leftOf(capacitorVolts[branch]), leftOf(amps[branch]), 0.0};
        right[branch] = {rightOf(capacitorVolts[branch]), rightOf(amps[branch]), 0.0};
    }
    left[hfBoost].inductorVolts = leftOf(inductorVolts);
    right[hfBoost].inductorVolts = rightOf(inductorVolts);
}

bool NetworkStatePair::isAtRest() const noexcept {
    bool zero = isZero(inductorVolts);
    for (std::size_t branch = 0; branch < networkBranchCount && zero; ++branch)
        zero = isZero(capacitorVolts[branch]) && isZero(amps[branch]);
    return zero;
}

// processSample written out per branch (DoublePair.h): the same operations on every value that is
// not zero. What is left out (an inductor of 0 H, currents added to 0) can only change the sign
// of a zero, and the row sums start at +0, so that never reaches the output.
void PassiveNetwork::processPairs(NetworkStatePair &state, analog::math::DoublePair *samples,
                                  int count) const noexcept {
    using analog::math::DoublePair;
    const PairValues &k = pair_;
    NetworkStatePair s = state;

    const auto history = [&](std::size_t branch) {
        return s.capacitorVolts[branch] + k.capacitorStep[branch] * s.amps[branch];
    };
    const auto advanceCapacitor = [&](std::size_t branch, DoublePair branchVolts,
                                      DoublePair branchHistory) {
        const DoublePair amps = k.conductance[branch] * (branchVolts - branchHistory);
        s.capacitorVolts[branch] =
            s.capacitorVolts[branch] + k.capacitorStep[branch] * (amps + s.amps[branch]);
        s.amps[branch] = amps;
    };

    for (int i = 0; i < count; ++i) {
        const DoublePair boostHistory =
            s.capacitorVolts[hfBoost] + k.boostHistoryStep * s.amps[hfBoost] - s.inductorVolts;
        const DoublePair hfAttenHistory = history(hfAtten);
        const DoublePair lfAttenHistory = history(lfAtten);
        const DoublePair lfBoostHistory = history(lfBoost);
        const DoublePair loadHistory = history(load);

        const DoublePair sourceAmps = k.emfGain * samples[i] / k.sourceOhms;
        const DoublePair boostAmps = k.conductance[hfBoost] * boostHistory;
        const DoublePair hfAttenAmps = k.conductance[hfAtten] * hfAttenHistory;
        const DoublePair lfAttenAmps = k.conductance[lfAtten] * lfAttenHistory;
        const DoublePair mainAmps = lfAttenAmps - boostAmps;
        const DoublePair outputAmps = k.conductance[load] * loadHistory - lfAttenAmps;
        const DoublePair lfAmps = k.conductance[lfBoost] * lfBoostHistory - hfAttenAmps;

        const auto nodeVolts = [&](Node node) {
            const auto &row = k.inverse[index(node) - firstSolvedNode];
            return analog::math::splat(0.0) + row[input] * sourceAmps +
                   row[hfBoostWiper] * boostAmps + row[mainNode] * mainAmps +
                   row[hfAttenWiper] * hfAttenAmps + row[output] * outputAmps +
                   row[lfNode] * lfAmps;
        };
        const DoublePair boostVolts = nodeVolts(hfBoostWiper);
        const DoublePair mainVolts = nodeVolts(mainNode);
        const DoublePair hfAttenVolts = nodeVolts(hfAttenWiper);
        const DoublePair outputVolts = nodeVolts(output);
        const DoublePair lfVolts = nodeVolts(lfNode);

        const DoublePair boostBefore = s.amps[hfBoost];
        advanceCapacitor(hfBoost, boostVolts - mainVolts, boostHistory);
        s.inductorVolts = k.inductorStep * (s.amps[hfBoost] - boostBefore) - s.inductorVolts;
        advanceCapacitor(hfAtten, hfAttenVolts - lfVolts, hfAttenHistory);
        advanceCapacitor(lfAtten, mainVolts - outputVolts, lfAttenHistory);
        advanceCapacitor(lfBoost, lfVolts, lfBoostHistory);
        advanceCapacitor(load, outputVolts, loadHistory);
        samples[i] = outputVolts;
    }
    state = s;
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
