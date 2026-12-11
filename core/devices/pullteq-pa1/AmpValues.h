#pragma once

#include <numbers>

// Spec §4 S3-S6 values used by the amplifier block (plan S4-S6). Every value carries its
// origin: SOURCED (document), DERIVED (calculated from sourced values), FIT (one number chosen so
// a hardware-shaped law meets a measurement of reference plugin A, a software comparison, D-016) or
// ASSUMED. Change the spec first, then this file.
namespace analog::pullteq_pa1::amp_values {

// S3, SOURCED: the HS-29 "steps the signal up 1:2" [MFR-5]. The core's S3 load has no step-up.
inline constexpr double interstageStepUp = 2.0;

// S6, SOURCED: S-217-D secondary per primary volt (1 / 4.47) [MFR-6, FOR-5].
inline constexpr double outputTransformerRatio = 0.224;
// S6, DERIVED: the rated 600 ohm load seen plate to plate (600 x 4.47^2).
inline constexpr double plateLoadOhms = 12000.0;
// S6, SOURCED for the CM-S217D replacement [MFR-6]; the original's value is not published.
inline constexpr double primaryHenries = 38.1;
// S6, DERIVED: where the magnetizing current equals the load current (50.1 Hz).
inline constexpr double magnetizingCornerHz =
    plateLoadOhms / (2.0 * std::numbers::pi * primaryHenries);
// S6, DERIVED in the spec: closed-loop LF corner "29 Hz / 12 = 2.4 Hz"; it gives -0.24 dB at
// 10 Hz against MEA-1's -0.2 to -0.3 dB.
inline constexpr double outputLowCornerHz = 2.4;
// S4-S6, DERIVED: how much the closed loop reduces anything the core or the 12AU7 stage adds,
// (1 + loop gain) x (1 + plate load / plate resistance). The two corners above fix it at 20.9,
// which is the spec's 21 dB of feedback (factor 12) with 16 kohm of 12AU7 plate resistance,
// plate to plate.
inline constexpr double loopDesensitivity = magnetizingCornerHz / outputLowCornerHz;

// S5, DERIVED from the schematic (40 V across each 4700 ohm cathode resistor): the 12AU7 pair
// idles at 8.5 mA per triode, and in class A that is the largest plate-to-plate signal current.
inline constexpr double outputStageIdleAmps = 0.0085;
// S5/S6, ASSUMED: owner's choice on 2026-11-28. 72 V keeps the original plugin's headroom
// (-1 dB at about +19 dBFS input, flat settings, 1 kHz). The hardware-derived value is 22.8 V
// peak (8.5 mA x 12 kohm, about +26.4 dBu at the secondary):
// outputStageIdleAmps * plateLoadOhms * outputTransformerRatio. Not a measured clip point.
// The manual rates "+21 dBm maximum peak output".
inline constexpr double tubeCurrentLimitVolts = 72.0;

// S4/S5, FIT: curvature of the tube stage below its limit, as the voltage scale of its cubic
// term. Set so the 3rd harmonic of a 1 kHz sine at 0 dBFS matches reference plugin A (-70.6 dBc).
// THD at +10 dBm stays far below the manual's 0.15 %.
inline constexpr double tubeCurvatureVolts = 30.5;
// S4/S5, FIT: push-pull imbalance (tube and part mismatch, Q5.3) as an offset of the working
// point. Set to reference plugin A's 2nd harmonic of a 1 kHz sine at 0 dBFS (-78.6 dBc).
inline constexpr double tubeImbalanceVolts = 0.59;

// S6 core (Version 3). Law: below saturation the permeability of a laminated nickel core rises
// with the flux (MFR-6 p3: THD in percent falls with level), in proportion to the flux at low
// level (Rayleigh region, standard magnetics; ASSUMED to hold for this core), so the
// magnetizing current falls behind the flux: M(f) = f / sqrt(1 + k|f|). Taken around a standing
// flux q0, distortion falls 1 dB (2nd) and 2 dB (3rd) per dB of level while the signal flux is
// below q0; above it the law's kink at zero total flux gives the slowly falling series of high
// orders [MFR-6 p5]. The high-flux growth (square root) is ASSUMED.
// FIT: k per volt of scaled flux, set to reference plugin A's 3rd harmonic of a 50 Hz sine at
// 0 dBFS (-58.7 dBc).
inline constexpr double coreRisePerVolt = 0.022;
// FIT: standing flux q0 from unequal plate currents (research 4.2, DC imbalance), in volts of
// scaled flux (the magnetizing current at q0 is q0 / plateLoadOhms / outputTransformerRatio, so
// 1 V is 0.37 mA of imbalance); set to reference plugin A's 2nd harmonic of the same sine
// (-57.6 dBc).
inline constexpr double coreStandingFluxVolts = 3.4;

// S6, FIT: one-pole HF roll-off chosen so the flat device (lf_freq 100 cps) reads -0.4 dB at
// 20 kHz against 1 kHz, as the original does [MEA-1]. MFR-6's replacement is flatter (0.5 dB to
// 40 kHz); the original's leakage and winding capacitance are open (Q6.1).
inline constexpr double outputHighCornerHz = 64000.0;
inline constexpr double outputHighMatchHz = 20000.0;

// S6 output loading. The 0 dB overall gain is rated into a 600 ohm load (schematic SCH-1 note,
// manual SVC-2 p4); a modern line input barely loads the output, so the same unit reads higher.
// Closed-loop output impedance at the S-217-D secondary: NOT a read value. 80 ohm is the top of
// the 65 to 80 ohm computed from the circuit (2 rp / 20 / feedback 12, plus secondary copper);
// the reissue's maker quotes "~50 ohms".
inline constexpr double outputSourceOhms = 80.0;
inline constexpr double ratedLoadOhms = 600.0;
// ASSUMED: input impedance of a typical modern balanced line input.
inline constexpr double bridgingLoadOhms = 10000.0;
// Level into the bridging load relative to the rated load (+1.02 dB), the same at every frequency.
inline constexpr double outputLoadGain =
    (bridgingLoadOhms / (bridgingLoadOhms + outputSourceOhms)) /
    (ratedLoadOhms / (ratedLoadOhms + outputSourceOhms));

} // namespace analog::pullteq_pa1::amp_values
