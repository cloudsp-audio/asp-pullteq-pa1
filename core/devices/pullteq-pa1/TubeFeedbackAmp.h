#pragma once

#include "components/math/DoublePair.h"
#include "devices/pullteq-pa1/AmpValues.h"

#include <cstdint>

namespace analog::pullteq_pa1 {

// Values in the units the spec uses (volts, V/V, Hz), all referred to the S-217-D secondary.
struct AmpConfig {
    double smallSignalGain; // closed loop, HS-29 secondary to S-217-D secondary
    double fullScaleVolts;  // volts per device sample (plan A1)
    double loopDesensitivity = amp_values::loopDesensitivity;           // > 1
    double tubeCurrentLimitVolts = amp_values::tubeCurrentLimitVolts;   // > 0, positive side
    double tubeNegativeLimitVolts = amp_values::tubeNegativeLimitVolts; // > 0, negative side
    double tubeCurvatureVolts = amp_values::tubeCurvatureVolts;         // > 0
    // 0 with equal limits gives a symmetric tube stage; the small-signal gain does not depend on
    // it.
    double tubeImbalanceVolts = amp_values::tubeImbalanceVolts;
    // Flux gain (AmpValues.h); 0 switches it off.
    double fluxGainPerVolt = amp_values::fluxGainPerVolt;                       // >= 0
    double fluxKneeVolts = amp_values::fluxKneeVolts;                           // >= 0
    double fluxKneeWidthVolts = amp_values::fluxKneeWidthVolts;                 // > 0
    double fluxNegativeKneeVolts = amp_values::fluxNegativeKneeVolts;           // >= 0
    double fluxNegativeKneeWidthVolts = amp_values::fluxNegativeKneeWidthVolts; // > 0
    // 0 gives odd harmonics only.
    double standingFluxVolts = amp_values::standingFluxVolts;
    double lowCornerHz = amp_values::outputLowCornerHz;
    double highCornerHz = amp_values::outputHighCornerHz;
    // highCornerHz is matched exactly at this frequency (clamped below Nyquist).
    double highMatchHz = amp_values::outputHighMatchHz;
};

// LinearGain: the first build's fixed make-up gain. StaticLoop: spec S4-S6 (the name is from
// pass 1, when the loop had no memory; tests and PullteqConfig use it).
enum class AmpVariant { LinearGain, StaticLoop };

// Spec S4-S6 as one block: the two tube stages inside the feedback loop, then the S-217-D output
// transformer as a high-pass whose flux sets a small gain (design-bass-harmonics, 2026-12-19).
//
// With v the loop's output, x the input, G the gain and D the loop desensitivity:
//   tube loop     v = J * S((D G x - (D - 1) v) / J)   no memory; J is the limit of the side
//                 the drive is on
//   low corner    e = v high-passed at lowCornerHz, low = v - e
//   flux          q = low * fluxReferenceHz / lowCornerHz
//   output        y = e * (1 + c (E(q + q0) - E(q0)))   E in AmpValues.h
// S(w) = w / (1 + c w^2 + w^8)^(1/8), shifted by the imbalance: nearly straight with a small
// cubic term, then a firm limit. One equation in v per sample, solved by bracketed Newton. The
// tube's DC stays in the flux on purpose: the constants are fitted with it. A one-pole low-pass
// for the transformer's top end follows.
class TubeFeedbackAmp {
  public:
    static constexpr int maxIterations = 16;

    // Throws std::invalid_argument if a value is out of range. Does not allocate.
    void prepare(const AmpConfig &config, AmpVariant variant, double sampleRate);
    void reset() noexcept;

    // Input and output in device samples (1.0 = fullScaleVolts) at the HS-29 secondary and
    // the S-217-D secondary. LinearGain returns smallSignalGain * input exactly.
    [[nodiscard]] double processSample(double input) noexcept;
    // Two amplifiers (left and right) prepared with the same config, over count finite samples in
    // place (count <= maxRunSamples). Each lane gives the same samples as processSample. Returns
    // false, with both amplifiers unchanged, if a result is not finite or the variant is
    // LinearGain; processSample handles those.
    static constexpr int maxRunSamples = 16;
    [[nodiscard]] static bool processPairs(TubeFeedbackAmp &left, TubeFeedbackAmp &right,
                                           analog::math::DoublePair *samples, int count) noexcept;

    // Non-finite input or output: the state was reset and the sample replaced by 0.
    [[nodiscard]] std::uint64_t getStageResetCount() const noexcept { return stageResetCount_; }
    // The solver hit maxIterations and kept its last bracketed estimate.
    [[nodiscard]] std::uint64_t getFallbackCount() const noexcept { return fallbackCount_; }

  private:
    // Limit J in volts and curvature c = 2 (J / tubeCurvatureVolts)^2 for one sign of the drive.
    struct TubeSide {
        double limit = 1.0;
        double curvature = 0.0;
    };
    [[nodiscard]] static TubeSide tubeSide(double limitVolts, double curvatureVolts) noexcept;
    struct TubePoint {
        double volts;
        double slope;
    };
    // One solve in progress: the bracket of the root and the current estimate of v.
    struct LoopState {
        double driveVolts;
        double low;
        double high;
        double output;
    };
    // The tube constants and solves in progress, two independent samples per pair.
    struct PairConstants {
        analog::math::DoublePair feedback, positiveLimit, negativeLimit, positiveCurvature,
            negativeCurvature, tubeOffset, tubeRestVolts, tubeScale, tolerance, lowestDrive,
            highestDrive, half, threeQuarters;
    };
    struct PairLoop {
        analog::math::DoublePair driveVolts, low, high, output;
        analog::math::PairMask active;
    };
    [[nodiscard]] PairConstants pairConstants() const noexcept;
    static void stepLoopPair(const PairConstants &k, PairLoop &loop) noexcept;
    // Input volts to tube volts for every lane, in place. Returns the lanes that hit
    // maxIterations.
    [[nodiscard]] int solveLoops(analog::math::DoublePair *volts, int pairs) const noexcept;
    [[nodiscard]] analog::math::DoublePair
    fluxSizePair(analog::math::DoublePair fluxVolts) const noexcept;
    [[nodiscard]] TubePoint tube(double driveVolts) const noexcept;
    [[nodiscard]] LoopState beginLoop(double inputVolts) const noexcept;
    [[nodiscard]] bool stepLoop(LoopState &loop) const noexcept;
    [[nodiscard]] double finishLoop(double tubeVolts) noexcept;
    [[nodiscard]] double fluxSize(double fluxVolts) const noexcept;
    [[nodiscard]] double solveLoop(double inputVolts) noexcept;
    [[nodiscard]] double checkedOutput(double output) noexcept;

    AmpVariant variant_ = AmpVariant::StaticLoop;
    double smallSignalGain_ = 1.0;
    double fullScaleVolts_ = 1.0;
    double driveGain_ = 1.0;
    double feedback_ = 0.0;
    TubeSide tubePositive_;
    TubeSide tubeNegative_;
    double tubeOffset_ = 0.0;
    double tubeRestVolts_ = 0.0;
    double tubeScale_ = 1.0;
    double tubeLowVolts_ = -1.0;
    double tubeHighVolts_ = 1.0;
    double lowCornerStep_ = 0.0;
    double highPassGain_ = 1.0;
    double fluxScale_ = 0.0;
    double fluxGain_ = 0.0;
    double fluxKnee_ = 0.0;
    double fluxKneeWidthSquared_ = 1.0;
    double fluxNegativeKnee_ = 0.0;
    double fluxNegativeKneeWidthSquared_ = 1.0;
    double standingFlux_ = 0.0;
    double standingFluxSize_ = 0.0;
    double lowPassGain_ = 1.0;
    double tolerance_ = 0.0;
    // Zero input solves to exactly zero, so silence needs no solving.
    bool restsAtZero_ = false;
    double lowCornerState_ = 0.0;
    double lowPassState_ = 0.0;
    std::uint64_t stageResetCount_ = 0;
    std::uint64_t fallbackCount_ = 0;
};

} // namespace analog::pullteq_pa1
