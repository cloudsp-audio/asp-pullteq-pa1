#pragma once

#include <array>

// Spec §4 S2 node list and tables, and §4 S3 for the load. Every value is read from the
// spec; change the spec first, then this file.
namespace analog::pullteq_pa1::network_values {

inline constexpr double hfBoostPotOhms = 10000.0;     // E2
inline constexpr double bandwidthPotOhms = 2500.0;    // E5
inline constexpr double hfAttenPotOhms = 1000.0;      // E8
inline constexpr double hfAttenSeriesOhms = 75.0;     // E9
inline constexpr double lfAttenPotOhms = 100000.0;    // E12
inline constexpr double lfAttenSeriesOhms = 1000.0;   // E14
inline constexpr double outputToLfNodeOhms = 10000.0; // E15
inline constexpr double lfBoostPotOhms = 10000.0;     // E16
// DEVIATES from spec S3, which infers 10.75 kOhm (43 kOhm reflected through 1:2, marked
// low confidence). With that load the maximum LF cut is 4 dB deeper than the factory
// sheet's 17.5 dB. A bridging load gives the factory ranges (13.5 / 17.5 dB) and matches
// reference plugin A's measurements within 0.5 dB rms (private reference data, not published).
// Any value above about 300 kOhm fits equally well. Spec question Q3.1 must be updated.
inline constexpr double loadOhms = 1.0e6;
inline constexpr double loadFarads = 1.1e-9; // S3, reflected 270 pF

// NOT a spec value: a pot at the end of its track is given this resistance so the
// network matrix stays well conditioned. Replace if pot end resistance is ever sourced.
inline constexpr double potEndOhms = 1.0;

inline constexpr std::array<double, 4> lfPositionsHz{20.0, 30.0, 60.0, 100.0};
inline constexpr std::array<double, 4> lfBoostFarads{1.83e-6, 1.15e-6, 550e-9, 330e-9}; // E17
inline constexpr std::array<double, 4> lfAttenFarads{68.2e-9, 39e-9, 20.2e-9, 12e-9};   // E13

inline constexpr std::array<double, 7> hfBoostPositionsHz{3000.0,  4000.0,  5000.0, 8000.0,
                                                          10000.0, 12000.0, 16000.0};
inline constexpr std::array<double, 7> hfBoostFarads{18e-9,  18e-9,  15e-9, 8.2e-9,
                                                     8.2e-9, 5.6e-9, 3.3e-9}; // E3
// E4, tap set V1 [FOR-1, MFR-2] and V1-VW [MFR-3]. Q2.10 is open: confidence low.
inline constexpr std::array<double, 7> hfTapHenriesV1{0.150, 0.082, 0.068, 0.047,
                                                      0.033, 0.033, 0.027};
inline constexpr std::array<double, 7> hfTapHenriesV1Vw{0.156,  0.0879, 0.0675, 0.0482,
                                                        0.0314, 0.0314, 0.0299};
// MFR-2 winding resistance per tap, used for both tap sets (Q2.4).
inline constexpr std::array<double, 7> hfTapOhms{18.0, 12.0, 11.0, 9.0, 8.0, 8.0, 7.0};

inline constexpr std::array<double, 3> hfAttenPositionsHz{5000.0, 10000.0, 20000.0};
inline constexpr std::array<double, 3> hfAttenFarads{288e-9, 136e-9, 68e-9}; // E10

} // namespace analog::pullteq_pa1::network_values
