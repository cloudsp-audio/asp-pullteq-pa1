#pragma once

#include <array>

// Spec §4 S2 node list and tables, and §4 S3 for the load. Values are read from the spec, except
// those marked FITTED: effective values solved from the response curves of the secondary
// reference in one joint fit at 96 kHz (2026-12-20, 367 dial settings), not claims about real
// parts. The spec's value stands beside each one.
namespace analog::pullteq_pa1::network_values {

inline constexpr double hfBoostPotOhms = 10000.0;              // E2
inline constexpr double bandwidthPotOhms = 2516.4470950612995; // E5, FITTED (spec: 2500)
inline constexpr double hfAttenPotOhms = 2000.6510526817533;   // E8, FITTED (spec: 1000)
// E12 and E16, the LF pots: AudioTaper.h
inline constexpr double lfAttenSeriesOhms = 46.46066519245285;  // E14, FITTED (spec: 1000)
inline constexpr double outputToLfNodeOhms = 2493.097290277105; // E15, FITTED (spec: 10000)
// DEVIATES from spec S3, which infers 10.75 kOhm (43 kOhm reflected through 1:2, marked low
// confidence) and 270 pF reflected to 1.1 nF. FITTED. Spec question Q3.1 must be updated.
inline constexpr double loadOhms = 4341165.559052554;
inline constexpr double loadFarads = 4.2664991310126657e-10;

// NOT a spec value: a pot at the end of its track is given this resistance so the
// network matrix stays well conditioned. Replace if pot end resistance is ever sourced.
inline constexpr double potEndOhms = 1.0;

inline constexpr std::array<double, 4> lfPositionsHz{20.0, 30.0, 60.0, 100.0};
// E17, FITTED (spec: 1.83, 1.15, 0.55, 0.33 uF)
inline constexpr std::array<double, 4> lfBoostFarads{1.81007107265702e-06, 7.72763208628336e-07,
                                                     4.098479383461362e-07, 2.4900739539381495e-07};
// E13, FITTED (spec: 68.2, 39, 20.2, 12 nF)
inline constexpr std::array<double, 4> lfAttenFarads{2.2126461240829017e-07, 1.280768528892518e-07,
                                                     5.311200438431189e-08, 2.992354371654653e-08};
// Series resistance of the E17 and E13 capacitors, FITTED (spec: none).
inline constexpr std::array<double, 4> lfBoostCapOhms{0.0191452790921965, 0.009073363897236968,
                                                      0.008835418858469338, 2.6520407720065364};
inline constexpr std::array<double, 4> lfAttenCapOhms{12.91771298829507, 3.7941442588136534,
                                                      0.17977826648750955, 0.02946665212499991};

inline constexpr std::array<double, 7> hfBoostPositionsHz{3000.0,  4000.0,  5000.0, 8000.0,
                                                          10000.0, 12000.0, 16000.0};
// E3, FITTED (spec: 18, 18, 15, 8.2, 8.2, 5.6, 3.3 nF)
inline constexpr std::array<double, 7> hfBoostFarads{
    2.103960728316422e-08, 1.6289872131786277e-08, 1.0871513419099294e-08, 8.148315316296619e-09,
    8.010296091962887e-09, 5.288088823648749e-09,  1.781659508079022e-09};
// E4, tap set V1 [FOR-1, MFR-2] and V1-VW [MFR-3]. Q2.10 is open: confidence low.
// V1 FITTED together with E3 (spec: 150, 82, 68, 47, 33, 33, 27 mH).
inline constexpr std::array<double, 7> hfTapHenriesV1{
    0.13920968846224205, 0.09303064287038662,  0.09351132959656971, 0.049425967321650305,
    0.03239086150218918, 0.033683027033882235, 0.05988450425603345};
inline constexpr std::array<double, 7> hfTapHenriesV1Vw{0.156,  0.0879, 0.0675, 0.0482,
                                                        0.0314, 0.0314, 0.0299};
// Winding resistance per tap, used for both tap sets (Q2.4). FITTED (MFR-2: 18, 12, 11, 9, 8, 8,
// 7 ohm).
inline constexpr std::array<double, 7> hfTapOhms{
    8.742987777177557,  0.8913027486547334, 3.6733515302100326, 10.484786697465623,
    13.647113570142627, 2.201057912533649,  23.058968014388807};

inline constexpr std::array<double, 3> hfAttenPositionsHz{5000.0, 10000.0, 20000.0};
// E9, FITTED (spec: 75 at every position)
inline constexpr std::array<double, 3> hfAttenSeriesOhms{102.35373546813746, 107.77482906083065,
                                                         116.16971803215505};
// E10, FITTED (spec: 288, 136, 68 nF)
inline constexpr std::array<double, 3> hfAttenFarads{2.392581855572265e-07, 1.1712673595847878e-07,
                                                     5.934359320048068e-08};

} // namespace analog::pullteq_pa1::network_values
