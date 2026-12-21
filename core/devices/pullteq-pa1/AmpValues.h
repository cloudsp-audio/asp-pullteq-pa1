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
// S6, FITTED to the secondary reference (lab report 2026-12-19): small-signal low corner of the
// amplifier. The spec derives 2.4 Hz ("29 Hz / 12").
inline constexpr double outputLowCornerHz = 1.0;
// S4-S6, DERIVED: how much the closed loop reduces anything the 12AU7 stage adds,
// (1 + loop gain) x (1 + plate load / plate resistance): magnetizingCornerHz over the spec's
// 2.4 Hz. It is the spec's 21 dB of feedback (factor 12) with 16 kohm of 12AU7 plate resistance,
// plate to plate. Independent of outputLowCornerHz.
inline constexpr double loopDesensitivity = 20.886;

// S5, DERIVED from the schematic (40 V across each 4700 ohm cathode resistor): the 12AU7 pair
// idles at 8.5 mA per triode, and in class A that is the largest plate-to-plate signal current.
inline constexpr double outputStageIdleAmps = 0.0085;
// S5/S6, FITTED to the secondary reference (2026-12-20): the largest positive and
// negative tube output. They differ because the reference clips unevenly; the DC this makes moves
// the transformer flux, which gives the even harmonics and the extra level of overloaded bass.
// The hardware-derived value is 22.8 V peak
// (8.5 mA x 12 kohm, about +26.4 dBu at the secondary):
// outputStageIdleAmps * plateLoadOhms * outputTransformerRatio. Not a measured clip point.
// The manual rates "+21 dBm maximum peak output".
inline constexpr double tubeCurrentLimitVolts = 107.68978455096686;
inline constexpr double tubeNegativeLimitVolts = 120.03023742043813;

// S4/S5, FITTED together with the limits and the flux gain: curvature of the tube stage below its
// limits, as the voltage scale of its cubic term. THD at +10 dBm stays far below the manual's
// 0.15 %.
inline constexpr double tubeCurvatureVolts = 32.12630904014311;
// S4/S5, FITTED in the same way: push-pull imbalance (tube and part mismatch, Q5.3) as an offset
// of the working point; sets the 2nd harmonic at low level.
inline constexpr double tubeImbalanceVolts = 0.8490450874229342;

// S6 flux gain, all FITTED to the secondary reference (2026-12-20); not
// values of real parts. The gain rises with the size of the transformer flux:
//   gain = 1 + c (E(q + q0) - E(q0)),
//   E(u) = (sqrt((u - k)^2 + w^2) + sqrt((u + kn)^2 + wn^2)) / 2
// nearly flat between the knees -kn and k, a straight line beyond them; the two knees differ
// because the reference's 4th to 7th harmonics of bass need it (2026-12-20). Flux falls as 1 /
// frequency, so the harmonics it adds belong to the bass. Flux is in volts: equal to the signal at
// fluxReferenceHz.
inline constexpr double fluxReferenceHz = magnetizingCornerHz;
inline constexpr double fluxGainPerVolt = 0.0015032387833360992;         // c
inline constexpr double fluxKneeVolts = 7.7448609551281535;              // k
inline constexpr double fluxKneeWidthVolts = 4.765463860945207;          // w
inline constexpr double fluxNegativeKneeVolts = 6.982959884672624;       // kn
inline constexpr double fluxNegativeKneeWidthVolts = 2.2239327555321777; // wn
inline constexpr double standingFluxVolts = 2.2431570570805848; // q0, gives the even harmonics

// S6, FITTED to the secondary reference together with the network (NetworkValues.h): one-pole HF
// roll-off. The original reads -0.4 dB at 20 kHz against 1 kHz [MEA-1]; its leakage and winding
// capacitance are open (Q6.1).
inline constexpr double outputHighCornerHz = 99029.57098238084;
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

// FITTED to the secondary reference (2026-12-20): +0.075 dB on the flat level.
inline constexpr double flatLevelTrim = 1.008695513749182;

} // namespace analog::pullteq_pa1::amp_values
