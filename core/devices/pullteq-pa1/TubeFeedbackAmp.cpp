// spec §4 S4 (12AX7 stage, feedback at the cathodes), S5 (12AU7 stage), S6 (S-217-D core and
// band edges): one closed loop that contains the output transformer.
#include "devices/pullteq-pa1/TubeFeedbackAmp.h"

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
           isPositiveFinite(config.tubeCurvatureVolts) &&
           std::isfinite(config.tubeImbalanceVolts) && std::isfinite(config.coreRisePerVolt) &&
           config.coreRisePerVolt >= 0.0 && std::isfinite(config.coreStandingFluxVolts) &&
           isPositiveFinite(config.lowCornerHz) && isPositiveFinite(config.highCornerHz) &&
           isPositiveFinite(config.highMatchHz) && isPositiveFinite(sampleRate) &&
           config.lowCornerHz * config.loopDesensitivity < highestMatchRatio * sampleRate;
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

// M(f) = f / sqrt(1 + k|f|): permeability f / M rises in proportion to |f| at low flux (the
// Rayleigh region) and more slowly later; M' > 0 everywhere and M is unbounded.
CurvePoint coreCurve(double flux, double rise) noexcept {
    const double grown = 1.0 + rise * std::abs(flux);
    const double root = std::sqrt(grown);
    return {flux / root, (grown + 1.0) / (2.0 * grown * root)};
}

} // namespace

void TubeFeedbackAmp::prepare(const AmpConfig &config, AmpVariant variant, double sampleRate) {
    if (!isValid(config, sampleRate))
        throw std::invalid_argument("TubeFeedbackAmp: config value out of range");

    variant_ = variant;
    smallSignalGain_ = config.smallSignalGain;
    fullScaleVolts_ = config.fullScaleVolts;
    driveGain_ = config.loopDesensitivity * config.smallSignalGain;
    feedback_ = config.loopDesensitivity - 1.0;

    tubeLimit_ = config.tubeCurrentLimitVolts;
    const double curvatureRatio = tubeLimit_ / config.tubeCurvatureVolts;
    tubeCurvature_ = 2.0 * curvatureRatio * curvatureRatio;
    // The working point sits off centre by the imbalance; value and slope there are taken out,
    // so the stage has exactly zero output and unit gain at rest.
    tubeOffset_ = config.tubeImbalanceVolts / tubeLimit_;
    const CurvePoint rest = tubeCurve(tubeOffset_, tubeCurvature_);
    tubeOffsetValue_ = rest.value;
    tubeScale_ = 1.0 / rest.slope;
    tubeLowVolts_ = tubeLimit_ * tubeScale_ * (-1.0 - tubeOffsetValue_);
    tubeHighVolts_ = tubeLimit_ * tubeScale_ * (1.0 - tubeOffsetValue_);

    coreRise_ = config.coreRisePerVolt;
    coreStandingFlux_ = config.coreStandingFluxVolts;
    const CurvePoint coreRest = coreCurve(coreStandingFlux_, coreRise_);
    coreRestCurrent_ = coreRest.value;
    coreRestScale_ = 1.0 / coreRest.slope;
    // The closed-loop corner is 1 / loopDesensitivity of the magnetizing corner; prewarping at
    // the closed-loop corner keeps the small-signal high-pass exact there.
    fluxStep_ =
        config.loopDesensitivity * std::tan(std::numbers::pi * config.lowCornerHz / sampleRate);
    linearGuessGain_ = 1.0 / config.loopDesensitivity;

    // Prewarped at highMatchHz instead of the corner, because the corner may lie above
    // Nyquist; the analog magnitude is then exact at highMatchHz.
    const double matchHz = std::min(config.highMatchHz, highestMatchRatio * sampleRate);
    const double integratorGain =
        config.highCornerHz / matchHz * std::tan(std::numbers::pi * matchHz / sampleRate);
    lowPassGain_ = integratorGain / (1.0 + integratorGain);
    tolerance_ = relativeTolerance * fullScaleVolts_;
    reset();
}

void TubeFeedbackAmp::reset() noexcept {
    fluxCarry_ = 0.0;
    magnetizingVolts_ = 0.0;
    lowPassState_ = 0.0;
}

// Tube current in the load against the drive, both in volts at the secondary.
TubeFeedbackAmp::TubePoint TubeFeedbackAmp::tube(double driveVolts) const noexcept {
    const CurvePoint point = tubeCurve(driveVolts / tubeLimit_ + tubeOffset_, tubeCurvature_);
    return {tubeLimit_ * tubeScale_ * (point.value - tubeOffsetValue_), tubeScale_ * point.slope};
}

// Newton starts from the answer of the loop with a straight tube curve, held inside what the
// tubes can deliver, with the magnetizing current of the previous sample (it moves little in one
// sample). Starting from the previous output instead lets Newton jump back and forth between the
// two limits when a sample leaves clipping.
TubeFeedbackAmp::LoopState TubeFeedbackAmp::beginLoop(double inputVolts) const noexcept {
    constexpr double unbounded = 1.0e300;
    const double driveVolts = driveGain_ * inputVolts;
    const double linear = (driveVolts - magnetizingVolts_) * linearGuessGain_;
    const double start =
        std::clamp(linear, tubeLowVolts_ - magnetizingVolts_, tubeHighVolts_ - magnetizingVolts_);
    return {driveVolts, fluxCarry_, -unbounded, unbounded, start, magnetizingVolts_};
}

// One Newton step on r(e) = e - tube(drive - feedback e) + core(flux(e)); true once converged.
// r rises with slope >= 1, so its one root lies within |r| of e on the side r points to: that
// brackets it from the first step. A step that would leave the bracket is replaced by its middle.
// At least one step is always taken, so silence decays to zero.
bool TubeFeedbackAmp::stepLoop(LoopState &loop, int iteration) noexcept {
    const TubePoint tubePoint = tube(loop.driveVolts - feedback_ * loop.output);
    const double flux = loop.fluxCarry + fluxStep_ * loop.output;
    const CurvePoint core = coreCurve(coreStandingFlux_ + flux, coreRise_);
    loop.magnetizingVolts = (core.value - coreRestCurrent_) * coreRestScale_;
    const double residual = loop.output - tubePoint.volts + loop.magnetizingVolts;
    const double slope =
        1.0 + feedback_ * tubePoint.slope + fluxStep_ * core.slope * coreRestScale_;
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
    if (std::abs(step) <= tolerance_) {
        ++iterationHistogram_[static_cast<std::size_t>(iteration)];
        return true;
    }
    return false;
}

// Stores the solved sample (trapezoidal flux update) and applies the transformer's top end as a
// TPT one-pole low-pass.
double TubeFeedbackAmp::finishLoop(const LoopState &loop) noexcept {
    const double flux = loop.fluxCarry + fluxStep_ * loop.output;
    fluxCarry_ = flux + fluxStep_ * loop.output;
    magnetizingVolts_ = loop.magnetizingVolts;
    const double rise = lowPassGain_ * (loop.output - lowPassState_);
    const double output = lowPassState_ + rise;
    lowPassState_ = output + rise;
    return output;
}

double TubeFeedbackAmp::solveLoop(double inputVolts) noexcept {
    LoopState loop = beginLoop(inputVolts);
    for (int iteration = 1; iteration <= maxIterations; ++iteration)
        if (stepLoop(loop, iteration))
            return finishLoop(loop);
    ++fallbackCount_;
    return finishLoop(loop);
}

double TubeFeedbackAmp::checkedOutput(double output) noexcept {
    if (std::isfinite(output) && std::isfinite(fluxCarry_) && std::isfinite(magnetizingVolts_) &&
        std::isfinite(lowPassState_))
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

DoublePair pairOf(double left, double right) noexcept { return analog::math::pairOf(left, right); }

} // namespace

// stepLoop for both amplifiers in one register pair. Each lane performs the same IEEE operations
// in the same order as stepLoop (DoublePair.h), so the result is bit-identical; the branches
// become per-lane selects. Returns the lanes that converged in this step.
PairMask TubeFeedbackAmp::stepLoopPair(const PairConstants &k, PairLoop &loop) noexcept {
    using analog::math::abs;
    using analog::math::sqrt;
    const DoublePair one = analog::math::splat(1.0);
    const DoublePair x = (loop.driveVolts - k.feedback * loop.output) / k.tubeLimit + k.tubeOffset;
    const DoublePair bounded = analog::math::clampPair(x, k.lowestDrive, k.highestDrive);
    const DoublePair squared = bounded * bounded;
    const DoublePair fourth = squared * squared;
    const DoublePair base = one + k.tubeCurvature * squared + fourth * fourth;
    const DoublePair root = sqrt(sqrt(sqrt(base)));
    const DoublePair tubeVolts = k.tubeVoltsScale * (bounded / root - k.tubeOffsetValue);
    const DoublePair tubeSlope =
        k.tubeScale * ((one + k.threeQuarterCurvature * squared) / (base * root));

    const DoublePair flux = loop.fluxCarry + k.fluxStep * loop.output;
    const DoublePair coreFlux = k.coreStandingFlux + flux;
    const DoublePair grown = one + k.coreRise * abs(coreFlux);
    const DoublePair coreRoot = sqrt(grown);
    const DoublePair coreValue = coreFlux / coreRoot;
    const DoublePair coreSlope = (grown + one) / (k.two * grown * coreRoot);
    const DoublePair magnetizing = (coreValue - k.coreRestCurrent) * k.coreRestScale;

    const DoublePair residual = loop.output - tubeVolts + magnetizing;
    const DoublePair slope =
        one + k.feedback * tubeSlope + k.fluxStep * coreSlope * k.coreRestScale;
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
    loop.magnetizingVolts = select(active, magnetizing, loop.magnetizingVolts);
    loop.high = select(active, high, loop.high);
    loop.low = select(active, low, loop.low);
    loop.output = select(active, next, loop.output);
    const PairMask finished = active & converged;
    loop.active = active & ~converged;
    return finished;
}

TubeFeedbackAmp::PairConstants
TubeFeedbackAmp::pairConstants(const TubeFeedbackAmp &left, const TubeFeedbackAmp &right) noexcept {
    const auto both = [&](double TubeFeedbackAmp::*member) {
        return pairOf(left.*member, right.*member);
    };
    return PairConstants{
        .feedback = both(&TubeFeedbackAmp::feedback_),
        .tubeLimit = both(&TubeFeedbackAmp::tubeLimit_),
        .tubeOffset = both(&TubeFeedbackAmp::tubeOffset_),
        .tubeCurvature = both(&TubeFeedbackAmp::tubeCurvature_),
        .threeQuarterCurvature = pairOf(0.75 * left.tubeCurvature_, 0.75 * right.tubeCurvature_),
        .tubeVoltsScale =
            pairOf(left.tubeLimit_ * left.tubeScale_, right.tubeLimit_ * right.tubeScale_),
        .tubeOffsetValue = both(&TubeFeedbackAmp::tubeOffsetValue_),
        .tubeScale = both(&TubeFeedbackAmp::tubeScale_),
        .fluxStep = both(&TubeFeedbackAmp::fluxStep_),
        .coreStandingFlux = both(&TubeFeedbackAmp::coreStandingFlux_),
        .coreRise = both(&TubeFeedbackAmp::coreRise_),
        .coreRestCurrent = both(&TubeFeedbackAmp::coreRestCurrent_),
        .coreRestScale = both(&TubeFeedbackAmp::coreRestScale_),
        .tolerance = both(&TubeFeedbackAmp::tolerance_),
        .lowestDrive = analog::math::splat(-largestCurveDrive),
        .highestDrive = analog::math::splat(largestCurveDrive),
        .two = analog::math::splat(2.0),
        .half = analog::math::splat(0.5),
    };
}

void TubeFeedbackAmp::processSamplePair(TubeFeedbackAmp &left, TubeFeedbackAmp &right,
                                        double leftInput, double rightInput, double &leftOutput,
                                        double &rightOutput) noexcept {
    processSamplePair(pairConstants(left, right), left, right, leftInput, rightInput, leftOutput,
                      rightOutput);
}

// Lockstep: each amplifier runs exactly the steps solveLoop would; a converged one waits.
void TubeFeedbackAmp::processSamplePair(const PairConstants &constants, TubeFeedbackAmp &left,
                                        TubeFeedbackAmp &right, double leftInput, double rightInput,
                                        double &leftOutput, double &rightOutput) noexcept {
    if (left.variant_ != AmpVariant::StaticLoop || right.variant_ != AmpVariant::StaticLoop ||
        !std::isfinite(leftInput) || !std::isfinite(rightInput)) {
        leftOutput = left.processSample(leftInput);
        rightOutput = right.processSample(rightInput);
        return;
    }
    LoopState leftLoop = left.beginLoop(leftInput * left.fullScaleVolts_);
    LoopState rightLoop = right.beginLoop(rightInput * right.fullScaleVolts_);
    PairLoop loop{.driveVolts = pairOf(leftLoop.driveVolts, rightLoop.driveVolts),
                  .fluxCarry = pairOf(leftLoop.fluxCarry, rightLoop.fluxCarry),
                  .low = pairOf(leftLoop.low, rightLoop.low),
                  .high = pairOf(leftLoop.high, rightLoop.high),
                  .output = pairOf(leftLoop.output, rightLoop.output),
                  .magnetizingVolts = pairOf(leftLoop.magnetizingVolts, rightLoop.magnetizingVolts),
                  .active = analog::math::maskOf(3)};
    bool leftDone = false;
    bool rightDone = false;
    for (int iteration = 1; iteration <= maxIterations && !(leftDone && rightDone); ++iteration) {
        const int finished = analog::math::bitsOf(stepLoopPair(constants, loop));
        if ((finished & 1) != 0) {
            leftDone = true;
            ++left.iterationHistogram_[static_cast<std::size_t>(iteration)];
        }
        if ((finished & 2) != 0) {
            rightDone = true;
            ++right.iterationHistogram_[static_cast<std::size_t>(iteration)];
        }
    }
    leftLoop.low = analog::math::leftOf(loop.low);
    leftLoop.high = analog::math::leftOf(loop.high);
    leftLoop.output = analog::math::leftOf(loop.output);
    leftLoop.magnetizingVolts = analog::math::leftOf(loop.magnetizingVolts);
    rightLoop.low = analog::math::rightOf(loop.low);
    rightLoop.high = analog::math::rightOf(loop.high);
    rightLoop.output = analog::math::rightOf(loop.output);
    rightLoop.magnetizingVolts = analog::math::rightOf(loop.magnetizingVolts);
    left.fallbackCount_ += leftDone ? 0u : 1u;
    right.fallbackCount_ += rightDone ? 0u : 1u;
    leftOutput = left.checkedOutput(left.finishLoop(leftLoop) / left.fullScaleVolts_);
    rightOutput = right.checkedOutput(right.finishLoop(rightLoop) / right.fullScaleVolts_);
}

} // namespace analog::pullteq_pa1
