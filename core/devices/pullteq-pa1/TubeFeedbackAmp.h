#pragma once

#include "components/math/DoublePair.h"
#include "devices/pullteq-pa1/AmpValues.h"

#include <array>
#include <cstdint>

namespace analog::pullteq_pa1 {

// Values in the units the spec uses (volts, V/V, Hz), all referred to the S-217-D secondary.
struct AmpConfig {
    double smallSignalGain; // closed loop, HS-29 secondary to S-217-D secondary
    double fullScaleVolts;  // volts per device sample (plan A1)
    double loopDesensitivity = amp_values::loopDesensitivity;         // > 1
    double tubeCurrentLimitVolts = amp_values::tubeCurrentLimitVolts; // > 0
    double tubeCurvatureVolts = amp_values::tubeCurvatureVolts;       // > 0
    // 0 gives a symmetric tube stage; the small-signal gain does not depend on it.
    double tubeImbalanceVolts = amp_values::tubeImbalanceVolts;
    double coreRisePerVolt = amp_values::coreRisePerVolt; // >= 0
    // 0 gives odd harmonics only.
    double coreStandingFluxVolts = amp_values::coreStandingFluxVolts;
    double lowCornerHz = amp_values::outputLowCornerHz; // closed loop
    double highCornerHz = amp_values::outputHighCornerHz;
    // highCornerHz is matched exactly at this frequency (clamped below Nyquist).
    double highMatchHz = amp_values::outputHighMatchHz;
};

// LinearGain: the first build's fixed make-up gain. StaticLoop: spec S4-S6 (the name is from
// pass 1, when the loop had no memory; tests and PullteqConfig use it).
enum class AmpVariant { LinearGain, StaticLoop };

// Spec S4-S6 as one block: the two tube stages, the S-217-D output transformer and the feedback
// taken from its tertiary winding, so the loop encloses the core (schematic SCH-1).
//
// With e the secondary voltage, x the input and D the loop desensitivity:
//   tube stage    j = J * S((D G x - (D - 1) e) / J)   current in the load, limited to +-J
//   core          m = (M(q0 + q) - M(q0)) / M'(q0)     magnetizing current
//                 M(f) = f / sqrt(1 + k|f|)
//   flux          dq/dt = 2 pi * magnetizingCornerHz * e
//   output        e = j - m
// q0 is the standing flux of unequal plate currents; dividing by M'(q0) keeps the small-signal
// inductance, so the low corner does not depend on the core constants.
// S(w) = w / (1 + c w^2 + w^8)^(1/8), shifted by the imbalance: nearly straight with a small
// cubic term, then a firm limit. At small signal this is the gain G with a high-pass at
// lowCornerHz. The magnetizing current uses up tube current, so the limit comes earlier at low
// frequency, and the loop corrects the core's distortion only while the tubes have current left.
// Trapezoidal rule; one equation in e per sample, solved by bracketed Newton. A one-pole
// low-pass for the transformer's top end follows.
class TubeFeedbackAmp {
  public:
    static constexpr int maxIterations = 16;

    // Throws std::invalid_argument if a value is out of range. Does not allocate.
    void prepare(const AmpConfig &config, AmpVariant variant, double sampleRate);
    void reset() noexcept;

    // Input and output in device samples (1.0 = fullScaleVolts) at the HS-29 secondary and
    // the S-217-D secondary. LinearGain returns smallSignalGain * input exactly.
    [[nodiscard]] double processSample(double input) noexcept;
    // Two independent amplifiers (left and right) for one sample each, solved side by side so
    // their Newton steps can overlap in the CPU. Each result is bit-identical to processSample.
    static void processSamplePair(TubeFeedbackAmp &left, TubeFeedbackAmp &right, double leftInput,
                                  double rightInput, double &leftOutput,
                                  double &rightOutput) noexcept;

    // Both amplifiers' fixed values, one lane each. Valid until either is prepared again.
    struct PairConstants {
        analog::math::DoublePair feedback, tubeLimit, tubeOffset, tubeCurvature,
            threeQuarterCurvature, tubeVoltsScale, tubeOffsetValue, tubeScale, fluxStep,
            coreStandingFlux, coreRise, coreRestCurrent, coreRestScale, tolerance, lowestDrive,
            highestDrive, two, half;
    };
    [[nodiscard]] static PairConstants pairConstants(const TubeFeedbackAmp &left,
                                                     const TubeFeedbackAmp &right) noexcept;
    // processSamplePair with the constants of pairConstants(left, right) computed once.
    static void processSamplePair(const PairConstants &constants, TubeFeedbackAmp &left,
                                  TubeFeedbackAmp &right, double leftInput, double rightInput,
                                  double &leftOutput, double &rightOutput) noexcept;

    // Non-finite input or output: the state was reset and the sample replaced by 0.
    [[nodiscard]] std::uint64_t getStageResetCount() const noexcept { return stageResetCount_; }
    // The solver hit maxIterations and kept its last bracketed estimate.
    [[nodiscard]] std::uint64_t getFallbackCount() const noexcept { return fallbackCount_; }
    // Samples solved in n iterations, at index n (index 0 unused).
    [[nodiscard]] const std::array<std::uint64_t, maxIterations + 1> &
    getIterationHistogram() const noexcept {
        return iterationHistogram_;
    }

  private:
    struct TubePoint {
        double volts;
        double slope;
    };
    // One solve in progress: the bracket of the root and the current estimate of e.
    struct LoopState {
        double driveVolts;
        double fluxCarry;
        double low;
        double high;
        double output;
        double magnetizingVolts;
    };
    // Both amplifiers' solves in progress, one lane each (processSamplePair).
    struct PairLoop {
        analog::math::DoublePair driveVolts, fluxCarry, low, high, output, magnetizingVolts;
        analog::math::PairMask active;
    };
    [[nodiscard]] static analog::math::PairMask stepLoopPair(const PairConstants &k,
                                                             PairLoop &loop) noexcept;
    [[nodiscard]] TubePoint tube(double driveVolts) const noexcept;
    [[nodiscard]] LoopState beginLoop(double inputVolts) const noexcept;
    [[nodiscard]] bool stepLoop(LoopState &loop, int iteration) noexcept;
    [[nodiscard]] double finishLoop(const LoopState &loop) noexcept;
    [[nodiscard]] double solveLoop(double inputVolts) noexcept;
    [[nodiscard]] double checkedOutput(double output) noexcept;

    AmpVariant variant_ = AmpVariant::StaticLoop;
    double smallSignalGain_ = 1.0;
    double fullScaleVolts_ = 1.0;
    double driveGain_ = 1.0;
    double feedback_ = 0.0;
    double tubeLimit_ = 1.0;
    double tubeCurvature_ = 0.0;
    double tubeOffset_ = 0.0;
    double tubeOffsetValue_ = 0.0;
    double tubeScale_ = 1.0;
    double tubeLowVolts_ = -1.0;
    double tubeHighVolts_ = 1.0;
    double coreRise_ = 0.0;
    double coreStandingFlux_ = 0.0;
    double coreRestCurrent_ = 0.0;
    double coreRestScale_ = 1.0;
    double fluxStep_ = 0.0;
    double linearGuessGain_ = 1.0;
    double lowPassGain_ = 1.0;
    double tolerance_ = 0.0;
    double fluxCarry_ = 0.0;
    double magnetizingVolts_ = 0.0;
    double lowPassState_ = 0.0;
    std::uint64_t stageResetCount_ = 0;
    std::uint64_t fallbackCount_ = 0;
    std::array<std::uint64_t, maxIterations + 1> iterationHistogram_{};
};

} // namespace analog::pullteq_pa1
