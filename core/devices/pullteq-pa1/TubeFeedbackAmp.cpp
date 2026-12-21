// spec §4 S4 (12AX7 stage, feedback at the cathodes), S5 (12AU7 stage): one closed
// loop; then S6 (S-217-D): low corner, flux gain and top end.
#include "devices/pullteq-pa1/TubeFeedbackAmp.h"

#include "devices/pullteq-pa1/PairChecks.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace analog::pullteq_pa1 {

namespace {

// Newton stops once a step is below this fraction of full scale (-240 dBFS).
constexpr double relativeTolerance = 1.0e-12;
constexpr double highestMatchRatio = 0.45;
// Far past this drive the tube curve is flat to the last bit; holding it there keeps w^8 finite
// for any finite input.
constexpr double largestCurveDrive = 1.0e30;

bool isPositiveFinite(double value) noexcept { return std::isfinite(value) && value > 0.0; }

bool isValid(const AmpConfig &config, double sampleRate) noexcept {
    return isPositiveFinite(config.smallSignalGain) && isPositiveFinite(config.fullScaleVolts) &&
           std::isfinite(config.loopDesensitivity) && config.loopDesensitivity > 1.0 &&
           isPositiveFinite(config.tubeCurrentLimitVolts) &&
           isPositiveFinite(config.tubeNegativeLimitVolts) &&
           isPositiveFinite(config.tubeCurvatureVolts) &&
           std::isfinite(config.tubeImbalanceVolts) && std::isfinite(config.fluxGainPerVolt) &&
           config.fluxGainPerVolt >= 0.0 && std::isfinite(config.fluxKneeVolts) &&
           config.fluxKneeVolts >= 0.0 && isPositiveFinite(config.fluxKneeWidthVolts) &&
           std::isfinite(config.fluxNegativeKneeVolts) && config.fluxNegativeKneeVolts >= 0.0 &&
           isPositiveFinite(config.fluxNegativeKneeWidthVolts) &&
           std::isfinite(config.standingFluxVolts) && isPositiveFinite(config.lowCornerHz) &&
           isPositiveFinite(config.highCornerHz) && isPositiveFinite(config.highMatchHz) &&
           isPositiveFinite(sampleRate) && config.lowCornerHz < highestMatchRatio * sampleRate;
}

struct CurvePoint {
    double value;
    double slope;
};

// S(w) = w / (1 + c w^2 + w^8)^(1/8): rises everywhere (S' > 0 for c >= 0), levels off at +-1.
CurvePoint tubeCurve(double drive, double curvature) noexcept {
    const double bounded = std::clamp(drive, -largestCurveDrive, largestCurveDrive);
    const double squared = bounded * bounded;
    const double fourth = squared * squared;
    const double base = 1.0 + curvature * squared + fourth * fourth;
    const double root = std::sqrt(std::sqrt(std::sqrt(base)));
    return {bounded / root, (1.0 + 0.75 * curvature * squared) / (base * root)};
}

} // namespace

TubeFeedbackAmp::TubeSide TubeFeedbackAmp::tubeSide(double limitVolts,
                                                    double curvatureVolts) noexcept {
    const double ratio = limitVolts / curvatureVolts;
    return {limitVolts, 2.0 * ratio * ratio};
}

void TubeFeedbackAmp::prepare(const AmpConfig &config, AmpVariant variant, double sampleRate) {
    if (!isValid(config, sampleRate))
        throw std::invalid_argument("TubeFeedbackAmp: config value out of range");

    variant_ = variant;
    smallSignalGain_ = config.smallSignalGain;
    fullScaleVolts_ = config.fullScaleVolts;
    driveGain_ = config.loopDesensitivity * config.smallSignalGain;
    feedback_ = config.loopDesensitivity - 1.0;

    tubePositive_ = tubeSide(config.tubeCurrentLimitVolts, config.tubeCurvatureVolts);
    tubeNegative_ = tubeSide(config.tubeNegativeLimitVolts, config.tubeCurvatureVolts);
    // The working point sits off centre by the imbalance; value and slope there are taken out,
    // so the stage has exactly zero output and unit gain at rest.
    tubeOffset_ = config.tubeImbalanceVolts;
    const TubeSide &restSide = tubeOffset_ > 0.0 ? tubePositive_ : tubeNegative_;
    const CurvePoint rest = tubeCurve(tubeOffset_ / restSide.limit, restSide.curvature);
    tubeRestVolts_ = restSide.limit * rest.value;
    tubeScale_ = 1.0 / rest.slope;
    tubeLowVolts_ = tubeScale_ * (-tubeNegative_.limit - tubeRestVolts_);
    tubeHighVolts_ = tubeScale_ * (tubePositive_.limit - tubeRestVolts_);

    // spec S6 low corner (TPT one-pole) and flux gain.
    lowCornerStep_ = std::tan(std::numbers::pi * config.lowCornerHz / sampleRate);
    highPassGain_ = 1.0 / (1.0 + lowCornerStep_);
    fluxScale_ = amp_values::fluxReferenceHz / config.lowCornerHz;
    fluxGain_ = config.fluxGainPerVolt;
    fluxKnee_ = config.fluxKneeVolts;
    fluxKneeWidthSquared_ = config.fluxKneeWidthVolts * config.fluxKneeWidthVolts;
    fluxNegativeKnee_ = config.fluxNegativeKneeVolts;
    fluxNegativeKneeWidthSquared_ =
        config.fluxNegativeKneeWidthVolts * config.fluxNegativeKneeWidthVolts;
    standingFlux_ = config.standingFluxVolts;
    standingFluxSize_ = fluxSize(standingFlux_);

    // Prewarped at highMatchHz instead of the corner, because the corner may lie above
    // Nyquist; the analog magnitude is then exact at highMatchHz.
    const double matchHz = std::min(config.highMatchHz, highestMatchRatio * sampleRate);
    const double integratorGain =
        config.highCornerHz / matchHz * std::tan(std::numbers::pi * matchHz / sampleRate);
    lowPassGain_ = integratorGain / (1.0 + integratorGain);
    tolerance_ = relativeTolerance * fullScaleVolts_;
    LoopState silence = beginLoop(0.0);
    restsAtZero_ = stepLoop(silence) && silence.output == 0.0;
    reset();
}

void TubeFeedbackAmp::reset() noexcept {
    lowCornerState_ = 0.0;
    lowPassState_ = 0.0;
}

// Tube current in the load against the drive, both in volts at the secondary.
TubeFeedbackAmp::TubePoint TubeFeedbackAmp::tube(double driveVolts) const noexcept {
    const double gridVolts = driveVolts + tubeOffset_;
    const TubeSide &side = gridVolts > 0.0 ? tubePositive_ : tubeNegative_;
    const CurvePoint point = tubeCurve(gridVolts / side.limit, side.curvature);
    return {tubeScale_ * (side.limit * point.value - tubeRestVolts_), tubeScale_ * point.slope};
}

// Newton starts from the answer of the loop with a straight tube curve, held inside what the
// tubes can deliver. Starting from the previous output instead lets Newton jump back and forth
// between the two limits when a sample leaves clipping.
TubeFeedbackAmp::LoopState TubeFeedbackAmp::beginLoop(double inputVolts) const noexcept {
    constexpr double unbounded = 1.0e300;
    const double start = std::clamp(smallSignalGain_ * inputVolts, tubeLowVolts_, tubeHighVolts_);
    return {driveGain_ * inputVolts, -unbounded, unbounded, start};
}

// One Newton step on r(v) = v - tube(drive - feedback v); true once converged.
// r rises with slope >= 1, so its one root lies within |r| of v on the side r points to: that
// brackets it from the first step. A step that would leave the bracket is replaced by its middle.
// At least one step is always taken, so silence decays to zero.
bool TubeFeedbackAmp::stepLoop(LoopState &loop) const noexcept {
    const TubePoint tubePoint = tube(loop.driveVolts - feedback_ * loop.output);
    const double residual = loop.output - tubePoint.volts;
    const double slope = 1.0 + feedback_ * tubePoint.slope;
    if (residual > 0.0) {
        loop.high = loop.output;
        loop.low = std::max(loop.low, loop.output - residual);
    } else {
        loop.low = loop.output;
        loop.high = std::min(loop.high, loop.output - residual);
    }
    double next = loop.output - residual / slope;
    if (!(next > loop.low && next < loop.high))
        next = 0.5 * (loop.low + loop.high);
    const double step = next - loop.output;
    loop.output = next;
    return std::abs(step) <= tolerance_;
}

// E(u) of the flux gain (AmpValues.h): a smooth |u| that is flat between the knees.
double TubeFeedbackAmp::fluxSize(double fluxVolts) const noexcept {
    const double below = fluxVolts - fluxKnee_;
    const double above = fluxVolts + fluxNegativeKnee_;
    return 0.5 * (std::sqrt(below * below + fluxKneeWidthSquared_) +
                  std::sqrt(above * above + fluxNegativeKneeWidthSquared_));
}

// spec S6 after the loop: low corner, flux gain, then the transformer's top end; both filters are
// TPT one-poles.
double TubeFeedbackAmp::finishLoop(double tubeVolts) noexcept {
    const double highPassed = (tubeVolts - lowCornerState_) * highPassGain_;
    const double lows = lowCornerState_ + lowCornerStep_ * highPassed;
    lowCornerState_ = lows + lowCornerStep_ * highPassed;
    const double gain =
        1.0 + fluxGain_ * (fluxSize(fluxScale_ * lows + standingFlux_) - standingFluxSize_);

    const double rise = lowPassGain_ * (highPassed * gain - lowPassState_);
    const double output = lowPassState_ + rise;
    lowPassState_ = output + rise;
    return output;
}

double TubeFeedbackAmp::solveLoop(double inputVolts) noexcept {
    LoopState loop = beginLoop(inputVolts);
    for (int iteration = 1; iteration <= maxIterations; ++iteration)
        if (stepLoop(loop))
            return finishLoop(loop.output);
    ++fallbackCount_;
    return finishLoop(loop.output);
}

double TubeFeedbackAmp::checkedOutput(double output) noexcept {
    if (std::isfinite(output) && std::isfinite(lowCornerState_) && std::isfinite(lowPassState_))
        return output;
    reset();
    ++stageResetCount_;
    return 0.0;
}

double TubeFeedbackAmp::processSample(double input) noexcept {
    if (variant_ == AmpVariant::LinearGain)
        return smallSignalGain_ * input;
    if (std::isfinite(input))
        return checkedOutput(solveLoop(input * fullScaleVolts_) / fullScaleVolts_);
    reset();
    ++stageResetCount_;
    return 0.0;
}

namespace {

using analog::math::DoublePair;
using analog::math::PairMask;
using analog::math::select;

// Enough independent solves to keep the divider and square root unit busy while each step waits
// for its own results; more would not fit the CPU's reorder window.
constexpr int pairsTogether = 4;

} // namespace

// stepLoop for two solves in one register pair. Each lane performs the same IEEE operations
// in the same order as stepLoop (DoublePair.h), so the result is bit-identical; the branches
// become per-lane selects. A converged lane keeps its result.
void TubeFeedbackAmp::stepLoopPair(const PairConstants &k, PairLoop &loop) noexcept {
    using analog::math::abs;
    using analog::math::sqrt;
    const DoublePair one = analog::math::splat(1.0);
    const DoublePair gridVolts = loop.driveVolts - k.feedback * loop.output + k.tubeOffset;
    const PairMask positive = gridVolts > analog::math::splat(0.0);
    const DoublePair limit = select(positive, k.positiveLimit, k.negativeLimit);
    const DoublePair curvature = select(positive, k.positiveCurvature, k.negativeCurvature);
    const DoublePair bounded =
        analog::math::clampPair(gridVolts / limit, k.lowestDrive, k.highestDrive);
    const DoublePair squared = bounded * bounded;
    const DoublePair fourth = squared * squared;
    const DoublePair base = one + curvature * squared + fourth * fourth;
    const DoublePair root = sqrt(sqrt(sqrt(base)));
    const DoublePair tubeVolts = k.tubeScale * (limit * (bounded / root) - k.tubeRestVolts);
    const DoublePair tubeSlope =
        k.tubeScale * ((one + k.threeQuarters * curvature * squared) / (base * root));

    const DoublePair residual = loop.output - tubeVolts;
    const DoublePair slope = one + k.feedback * tubeSlope;
    const PairMask rising = residual > analog::math::splat(0.0);
    const DoublePair overshoot = loop.output - residual;
    const DoublePair high =
        select(rising, loop.output, analog::math::minPair(loop.high, overshoot));
    const DoublePair low = select(rising, analog::math::maxPair(loop.low, overshoot), loop.output);
    const DoublePair newton = loop.output - residual / slope;
    const PairMask inside = (newton > low) & (newton < high);
    const DoublePair next = select(inside, newton, k.half * (low + high));
    const PairMask converged = abs(next - loop.output) <= k.tolerance;

    const PairMask active = loop.active;
    loop.high = select(active, high, loop.high);
    loop.low = select(active, low, loop.low);
    loop.output = select(active, next, loop.output);
    loop.active = active & ~converged;
}

TubeFeedbackAmp::PairConstants TubeFeedbackAmp::pairConstants() const noexcept {
    using analog::math::splat;
    return PairConstants{
        .feedback = splat(feedback_),
        .positiveLimit = splat(tubePositive_.limit),
        .negativeLimit = splat(tubeNegative_.limit),
        .positiveCurvature = splat(tubePositive_.curvature),
        .negativeCurvature = splat(tubeNegative_.curvature),
        .tubeOffset = splat(tubeOffset_),
        .tubeRestVolts = splat(tubeRestVolts_),
        .tubeScale = splat(tubeScale_),
        .tolerance = splat(tolerance_),
        .lowestDrive = splat(-largestCurveDrive),
        .highestDrive = splat(largestCurveDrive),
        .half = splat(0.5),
        .threeQuarters = splat(0.75),
    };
}

// The tube loop has no memory, so neighbouring samples are solved together. Every lane takes
// exactly the steps solveLoop would; a converged one waits.
int TubeFeedbackAmp::solveLoops(DoublePair *volts, int pairs) const noexcept {
    using analog::math::splat;
    constexpr double unbounded = 1.0e300;
    const PairConstants constants = pairConstants();
    const DoublePair smallSignalGain = splat(smallSignalGain_);
    const DoublePair driveGain = splat(driveGain_);
    const DoublePair lowest = splat(tubeLowVolts_);
    const DoublePair highest = splat(tubeHighVolts_);
    int unfinished = 0;
    for (int first = 0; first < pairs; first += pairsTogether) {
        const int count = std::min(pairsTogether, pairs - first);
        PairLoop loops[pairsTogether];
        for (int i = 0; i < count; ++i) {
            const DoublePair input = volts[first + i];
            loops[i] = {driveGain * input, splat(-unbounded), splat(unbounded),
                        analog::math::clampPair(smallSignalGain * input, lowest, highest),
                        analog::math::maskOf(3)};
        }
        int active = 1;
        for (int iteration = 1; iteration <= maxIterations && active != 0; ++iteration) {
            active = 0;
            for (int i = 0; i < count; ++i) {
                stepLoopPair(constants, loops[i]);
                active |= analog::math::bitsOf(loops[i].active);
            }
        }
        for (int i = 0; i < count; ++i) {
            volts[first + i] = loops[i].output;
            const int lanes = analog::math::bitsOf(loops[i].active);
            unfinished += (lanes & 1) + (lanes >> 1);
        }
    }
    return unfinished;
}

DoublePair TubeFeedbackAmp::fluxSizePair(DoublePair fluxVolts) const noexcept {
    using analog::math::splat;
    using analog::math::sqrt;
    const DoublePair below = fluxVolts - splat(fluxKnee_);
    const DoublePair above = fluxVolts + splat(fluxNegativeKnee_);
    return splat(0.5) * (sqrt(below * below + splat(fluxKneeWidthSquared_)) +
                         sqrt(above * above + splat(fluxNegativeKneeWidthSquared_)));
}

bool TubeFeedbackAmp::processPairs(TubeFeedbackAmp &left, TubeFeedbackAmp &right,
                                   DoublePair *samples, int count) noexcept {
    using analog::math::leftOf;
    using analog::math::pairOf;
    using analog::math::rightOf;
    using analog::math::splat;
    const TubeFeedbackAmp &k = left;
    if (k.variant_ != AmpVariant::StaticLoop)
        return false;

    bool silent = k.restsAtZero_;
    for (int i = 0; i < count && silent; ++i)
        silent = isZero(samples[i]);
    DoublePair lowCornerState = pairOf(left.lowCornerState_, right.lowCornerState_);
    DoublePair lowPassState = pairOf(left.lowPassState_, right.lowPassState_);
    if (silent && isZero(lowCornerState) && isZero(lowPassState)) {
        std::fill_n(samples, count, splat(0.0));
        return true;
    }

    DoublePair volts[maxRunSamples];
    const DoublePair fullScaleVolts = splat(k.fullScaleVolts_);
    for (int i = 0; i < count; ++i)
        volts[i] = samples[i] * fullScaleVolts;
    const int unfinished = silent ? 0 : k.solveLoops(volts, count);

    // finishLoop, same operations in the same order.
    const DoublePair highPassGain = splat(k.highPassGain_);
    const DoublePair lowCornerStep = splat(k.lowCornerStep_);
    const DoublePair fluxGain = splat(k.fluxGain_);
    const DoublePair fluxScale = splat(k.fluxScale_);
    const DoublePair standingFlux = splat(k.standingFlux_);
    const DoublePair standingFluxSize = splat(k.standingFluxSize_);
    const DoublePair lowPassGain = splat(k.lowPassGain_);
    bool finite = true;
    for (int i = 0; i < count; ++i) {
        const DoublePair highPassed = (volts[i] - lowCornerState) * highPassGain;
        const DoublePair lows = lowCornerState + lowCornerStep * highPassed;
        lowCornerState = lows + lowCornerStep * highPassed;
        const DoublePair gain =
            splat(1.0) +
            fluxGain * (k.fluxSizePair(fluxScale * lows + standingFlux) - standingFluxSize);
        const DoublePair rise = lowPassGain * (highPassed * gain - lowPassState);
        const DoublePair output = lowPassState + rise;
        lowPassState = output + rise;
        volts[i] = output / fullScaleVolts;
        finite = finite && isFinite(volts[i]);
    }
    // A state that stops being finite stays so; checking the last one covers the run.
    if (!finite || !isFinite(lowCornerState) || !isFinite(lowPassState))
        return false;

    std::copy_n(volts, count, samples);
    left.lowCornerState_ = leftOf(lowCornerState);
    right.lowCornerState_ = rightOf(lowCornerState);
    left.lowPassState_ = leftOf(lowPassState);
    right.lowPassState_ = rightOf(lowPassState);
    left.fallbackCount_ += static_cast<std::uint64_t>(unfinished);
    return true;
}

} // namespace analog::pullteq_pa1
