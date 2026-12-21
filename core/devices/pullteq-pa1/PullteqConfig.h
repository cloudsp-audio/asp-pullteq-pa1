#pragma once

#include "devices/pullteq-pa1/TubeFeedbackAmp.h"

namespace analog::pullteq_pa1 {

// Spec §4 S1: the unit is rated for a 600 ohm line ("600 ohms, matching", manual SVC-2 p4).
inline constexpr double vintageGeneratorOhms = 600.0;
inline constexpr double lowImpedanceGeneratorOhms = 0.0;
// FITTED to the secondary reference (2026-12-20): with the 620 ohm termination the
// network sees 0.80 ohm. The spec's 600 ohm line gives 305 ohm.
inline constexpr double defaultGeneratorOhms = 0.7973538061940857;
// Plan S4-S6 A1 (approved): a sample value of 1.0 is 9.76 V instantaneous, so a
// full-scale sine is 6.90 V rms (+19.0 dBu) and +10 dBm (2.45 V rms at the output) is a peak
// sample of 0.355. Only the nonlinear amplifier depends on it.
inline constexpr double defaultFullScaleVolts = 9.76;

// Spec §3 build/test settings, Q2.10 (D-006): which HF inductor tap inductances to use.
enum class HfTapSet { v1, v1Vw };

// Code-level settings, fixed per instance. Not plugin parameters.
struct PullteqConfig {
    double generatorOhms = defaultGeneratorOhms; // [0, 100000]
    HfTapSet hfTapSet = HfTapSet::v1;
    double fullScaleVolts = defaultFullScaleVolts; // > 0
    // LinearGain reproduces the first build bit for bit (no tube block, no S6 transformer).
    AmpVariant ampVariant = AmpVariant::StaticLoop;
    // Spec §4 S4-S6 saturation and low corner; meaning and units in AmpConfig.
    double tubeCurrentLimitVolts = amp_values::tubeCurrentLimitVolts;
    double tubeNegativeLimitVolts = amp_values::tubeNegativeLimitVolts;
    double tubeCurvatureVolts = amp_values::tubeCurvatureVolts;
    double tubeImbalanceVolts = amp_values::tubeImbalanceVolts;
    double fluxGainPerVolt = amp_values::fluxGainPerVolt;
    double fluxKneeVolts = amp_values::fluxKneeVolts;
    double fluxKneeWidthVolts = amp_values::fluxKneeWidthVolts;
    double fluxNegativeKneeVolts = amp_values::fluxNegativeKneeVolts;
    double fluxNegativeKneeWidthVolts = amp_values::fluxNegativeKneeWidthVolts;
    double standingFluxVolts = amp_values::standingFluxVolts;
    double outputLowCornerHz = amp_values::outputLowCornerHz;
};

} // namespace analog::pullteq_pa1
