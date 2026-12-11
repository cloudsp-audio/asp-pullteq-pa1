#pragma once

// Independent frequency-domain solution of the Pullteq P-A1 passive network, written from the
// spec node list (private device spec, section 4, S1+S2+S3, key IN) and
// sharing nothing
// with core/: its own values, its own complex nodal solve, no companion models, no prewarp.
// Output is the N_OUT voltage per generator volt, times the make-up gain that restores the
// flat insertion loss (spec section 2: S4-S6 stand-in).
//
// deviceResponseDb() adds the linear small-signal model of S3-S6 for the full device
// (AmpVariant::StaticLoop), again from the spec only:
//  - Amplifier: S3 step-up x2 times the closed-loop gain of S4+S5+S6 (loop of beta 0.107 around
//    a forward gain A). The spec requires a 0 dB unit (section 2, S4 "0 dB overall check"), so
//    the closed-loop gain is whatever restores the flat insertion loss of the network with the
//    0 ohm source; the amplifier is one fixed circuit, so a non-zero generator does not
//    re-calibrate it. The open-loop gain follows from the closed-loop one.
//  - S6: low corner 2.4 Hz (spec S6 "Decision for the build": 29 Hz / 12, giving -0.24 dB at
//    10 Hz) as a first-order high-pass; a first-order low-pass at the single corner that gives
//    the whole flat unit (lf 100 cps, every control 0) -0.4 dB at 20 kHz (MEA-1). The spec
//    gives no HF data for S6 itself (leakage 19 mH is a replacement's; winding C is open), so
//    that corner is a target-derived value, not a transformer-derived one (spec gap, reported).

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <map>
#include <cstddef>
#include <numbers>
#include <utility>
#include <vector>

namespace pullteq_reference {

using Complex = std::complex<double>;

struct Controls {
    double lfFreqHz = 100.0;
    double lfBoost = 0.0;       // dial 0..10
    double lfAtten = 0.0;       // dial 0..10
    double hfBoostFreqHz = 10000.0;
    double hfBoost = 0.0;       // dial 0..10
    double hfBandwidth = 5.0;   // dial 0 (sharp) .. 10 (broad)
    double hfAtten = 0.0;       // dial 0..10
    double hfAttenFreqHz = 20000.0;
    bool keyIn = true;
};

enum class TapSet { v1, v1Vw };

struct Load {
    double ohms;
    double farads;
};

// Spec S3 as written: 43 kOhm / 4 reflected through 1:2, 270 pF x 4 (marked low confidence).
inline constexpr Load specLoad{10750.0, 1.1e-9};
// The load the core deliberately uses instead (NetworkValues.h: DEVIATES from spec S3, fitted to
// the factory 13.5 / 17.5 dB ranges). Kept here as a number, not as shared code.
inline constexpr Load coreLoad{1.0e6, 1.1e-9};

namespace spec {
// E1 620 ohm termination, S1 ideal 1:1 transformer [INF].
inline constexpr double terminationOhms = 620.0;
inline constexpr double hfBoostPot = 10000.0;   // E2
inline constexpr double bandwidthPot = 2500.0;  // E5
inline constexpr double hfAttenPot = 1000.0;    // E8
inline constexpr double hfAttenSeries = 75.0;   // E9
inline constexpr double lfAttenPot = 100000.0;  // E12
inline constexpr double lfAttenSeries = 1000.0; // E14
inline constexpr double outputToLfNode = 10000.0; // E15
inline constexpr double lfBoostPot = 10000.0;   // E16

inline constexpr std::array<double, 4> lfHz{20.0, 30.0, 60.0, 100.0};
inline constexpr std::array<double, 4> lfBoostFarads{1.83e-6, 1.15e-6, 550e-9, 330e-9};
inline constexpr std::array<double, 4> lfAttenFarads{68.2e-9, 39e-9, 20.2e-9, 12e-9};

inline constexpr std::array<double, 7> hfBoostHz{3000, 4000, 5000, 8000, 10000, 12000, 16000};
inline constexpr std::array<double, 7> hfBoostFarads{18e-9, 18e-9, 15e-9, 8.2e-9,
                                                     8.2e-9, 5.6e-9, 3.3e-9};
inline constexpr std::array<double, 7> tapHenriesV1{0.150, 0.082, 0.068, 0.047, 0.033, 0.033, 0.027};
inline constexpr std::array<double, 7> tapHenriesV1Vw{0.156, 0.0879, 0.0675, 0.0482,
                                                      0.0314, 0.0314, 0.0299};
inline constexpr std::array<double, 7> tapOhms{18, 12, 11, 9, 8, 8, 7};

inline constexpr std::array<double, 3> hfAttenHz{5000, 10000, 20000};
inline constexpr std::array<double, 3> hfAttenFarads{288e-9, 136e-9, 68e-9};

// Spec Q2.7: pot taper and dial calibration are unpublished. The two audio-taper pots use the
// dial-to-fraction table that the core documents as fitted to reference plugin curves
// (dial 0, 2, 5, 7, 10). Copied as numbers so a change of the fit is noticed; linear pots are
// linear as the spec says.
struct TaperPoint {
    double dial;
    double fraction;
};
inline constexpr std::array<TaperPoint, 5> lfBoostTaper{
    {{0.0, 0.0}, {2.0, 0.0059}, {5.0, 0.1534}, {7.0, 0.5755}, {10.0, 1.0}}};
inline constexpr std::array<TaperPoint, 5> lfAttenTaper{
    {{0.0, 0.0}, {2.0, 0.0130}, {5.0, 0.1968}, {7.0, 0.5681}, {10.0, 1.0}}};
} // namespace spec

inline double taperFraction(const std::array<spec::TaperPoint, 5> &taper, double dial) {
    for (std::size_t i = 1; i < taper.size(); ++i)
        if (dial <= taper[i].dial) {
            const double t = (dial - taper[i - 1].dial) / (taper[i].dial - taper[i - 1].dial);
            return taper[i - 1].fraction + t * (taper[i].fraction - taper[i - 1].fraction);
        }
    return taper.back().fraction;
}

template <std::size_t N>
std::size_t nearestIndex(const std::array<double, N> &values, double target) {
    std::size_t best = 0;
    for (std::size_t i = 1; i < N; ++i)
        if (std::abs(values[i] - target) < std::abs(values[best] - target))
            best = i;
    return best;
}

namespace detail {

// Nodes of the spec list. N_SW is merged into N_M and N_HC into N_X (key IN closes both).
enum Node : int { gnd = -1, nIn, nW, nC, nL, nM, nHW, nHR, nX, n4, nOut, nodeCount };

// A pot or wire cannot be exactly 0 ohm in a nodal solve; 1 milliohm is below every
// measurable effect against the kilohm values around it.
constexpr double minimumOhms = 1.0e-3;

struct System {
    std::array<std::array<Complex, nodeCount>, nodeCount> a{};
    std::array<Complex, nodeCount> b{};

    void admittance(int from, int to, Complex y) {
        if (from != gnd)
            a[from][from] += y;
        if (to != gnd)
            a[to][to] += y;
        if (from != gnd && to != gnd) {
            a[from][to] -= y;
            a[to][from] -= y;
        }
    }
    void resistor(int from, int to, double ohms) {
        admittance(from, to, 1.0 / std::max(ohms, minimumOhms));
    }
};

inline std::array<Complex, nodeCount> solve(System s) {
    constexpr int n = nodeCount;
    for (int col = 0; col < n; ++col) {
        int pivot = col;
        for (int row = col + 1; row < n; ++row)
            if (std::abs(s.a[row][col]) > std::abs(s.a[pivot][col]))
                pivot = row;
        std::swap(s.a[col], s.a[pivot]);
        std::swap(s.b[col], s.b[pivot]);
        for (int row = col + 1; row < n; ++row) {
            const Complex factor = s.a[row][col] / s.a[col][col];
            for (int k = col; k < n; ++k)
                s.a[row][k] -= factor * s.a[col][k];
            s.b[row] -= factor * s.b[col];
        }
    }
    std::array<Complex, nodeCount> x{};
    for (int row = n - 1; row >= 0; --row) {
        Complex sum = s.b[row];
        for (int k = row + 1; k < n; ++k)
            sum -= s.a[row][k] * x[k];
        x[row] = sum / s.a[row][row];
    }
    return x;
}

// N_OUT per generator volt at hz, no make-up gain.
inline Complex rawGain(const Controls &c, TapSet taps, Load load, double generatorOhms,
                       double hz) {
    const Complex jw(0.0, 2.0 * std::numbers::pi * hz);
    const std::size_t lf = nearestIndex(spec::lfHz, c.lfFreqHz);
    const std::size_t hfB = nearestIndex(spec::hfBoostHz, c.hfBoostFreqHz);
    const std::size_t hfA = nearestIndex(spec::hfAttenHz, c.hfAttenFreqHz);
    const auto &henries = taps == TapSet::v1 ? spec::tapHenriesV1 : spec::tapHenriesV1Vw;

    // Key OUT = every boost and attenuate control at zero (spec section 3, Q2.5a).
    const double lfBoostDial = c.keyIn ? c.lfBoost : 0.0;
    const double lfAttenDial = c.keyIn ? c.lfAtten : 0.0;
    const double hfBoostDial = c.keyIn ? c.hfBoost : 0.0;
    const double hfAttenDial = c.keyIn ? c.hfAtten : 0.0;

    const double boostFraction = hfBoostDial / 10.0;  // 1 = wiper at N_IN
    const double attenFraction = hfAttenDial / 10.0;  // 1 = wiper at N_M
    const double bandwidthOhms = c.hfBandwidth / 10.0 * spec::bandwidthPot;
    const double lfAttenOhms = taperFraction(spec::lfAttenTaper, lfAttenDial) * spec::lfAttenPot;
    const double lfBoostOhms = taperFraction(spec::lfBoostTaper, lfBoostDial) * spec::lfBoostPot;

    // S1: generator through an ideal 1:1 transformer with E1 across the secondary.
    const double sourceOhms = generatorOhms * spec::terminationOhms /
                              (generatorOhms + spec::terminationOhms);
    const double sourceVolts = spec::terminationOhms / (generatorOhms + spec::terminationOhms);

    System s;
    s.resistor(nIn, gnd, std::max(sourceOhms, minimumOhms));
    s.b[nIn] = sourceVolts / std::max(sourceOhms, minimumOhms);

    s.resistor(nIn, nW, (1.0 - boostFraction) * spec::hfBoostPot);                  // E2
    s.resistor(nW, nM, boostFraction * spec::hfBoostPot);                           // E2
    s.admittance(nW, nC, jw * spec::hfBoostFarads[hfB]);                            // E3
    s.admittance(nC, nL, 1.0 / (spec::tapOhms[hfB] + jw * henries[hfB]));           // E4
    s.resistor(nL, nM, bandwidthOhms);                                              // E5, E6 IN
    s.resistor(nM, nHW, (1.0 - attenFraction) * spec::hfAttenPot);                  // E8
    s.resistor(nHW, nX, attenFraction * spec::hfAttenPot);                          // E8
    s.resistor(nHW, nHR, spec::hfAttenSeries);                                      // E9
    s.admittance(nHR, nX, jw * spec::hfAttenFarads[hfA]);                           // E10, E11 IN
    s.resistor(nM, n4, lfAttenOhms);                                                // E12
    s.admittance(nM, nOut, jw * spec::lfAttenFarads[lf]);                           // E13
    s.resistor(n4, nOut, spec::lfAttenSeries);                                      // E14
    s.resistor(nOut, nX, spec::outputToLfNode);                                     // E15
    s.resistor(nX, gnd, lfBoostOhms);                                               // E16
    s.admittance(nX, gnd, jw * spec::lfBoostFarads[lf]);                            // E17
    s.resistor(nOut, gnd, load.ohms);                                               // S3
    s.admittance(nOut, gnd, jw * load.farads);                                      // S3
    // E7 (1 MOhm across the closed SW2c) has both ends on N_M and carries no current.
    return solve(s)[nOut];
}

} // namespace detail

// Resistive-only network (frequency -> 0), every control at zero: the "flat midband" level.
inline double flatInsertionGain(Load load, double generatorOhms) {
    return std::abs(detail::rawGain(Controls{}, TapSet::v1, load, generatorOhms, 1.0e-3));
}

inline double responseDb(const Controls &c, TapSet taps, Load load, double generatorOhms,
                         double hz) {
    const double gain = std::abs(detail::rawGain(c, taps, load, generatorOhms, hz)) /
                        flatInsertionGain(load, generatorOhms);
    return 20.0 * std::log10(gain);
}

namespace spec {
// S6 "Decision for the build": closed-loop LF corner 29 Hz / 12.
inline constexpr double s6LowCornerHz = 2.4;
// Whole unit, 100 cps, all controls 0, at 20 kHz against 1 kHz [MEA-1].
inline constexpr double wholeUnitAt20kHzDb = -0.4;
// S4 beta, cathodes, differential, per secondary volt [INF].
inline constexpr double feedbackBeta = 0.107;
// S3 HS-29 steps the signal up 1:2.
inline constexpr double interstageStepUp = 2.0;
} // namespace spec

// Closed-loop small-signal gain of S4+S5+S6 (per HS-29 secondary volt) that makes the unit 0 dB.
inline double amplifierClosedLoopGain(Load load) {
    return 1.0 / (spec::interstageStepUp * flatInsertionGain(load, 0.0));
}

// Open-loop gain A that gives that closed-loop gain with beta around it: Gcl = A / (1 + beta A)
// is the usual negative-feedback law. The spec's own value is about 100 (section 4, S4).
inline double amplifierOpenLoopGain(Load load) {
    const double closed = amplifierClosedLoopGain(load);
    return closed / (1.0 - spec::feedbackBeta * closed);
}

namespace detail {

inline double s6HighCornerHz(const Controls &flat, TapSet taps, Load load) {
    const auto wholeUnitDb = [&](double highCornerHz) {
        const double hz = 20000.0;
        const double passive = 20.0 * std::log10(std::abs(rawGain(flat, taps, load, 0.0, hz)) /
                                                 flatInsertionGain(load, 0.0));
        const double lowPass = -10.0 * std::log10(1.0 + (hz / highCornerHz) * (hz / highCornerHz));
        const double highPass =
            -10.0 * std::log10(1.0 + (spec::s6LowCornerHz / hz) * (spec::s6LowCornerHz / hz));
        return passive + lowPass + highPass;
    };
    double low = 5000.0, high = 5.0e6; // whole-unit level rises with the corner
    for (int i = 0; i < 80; ++i) {
        const double middle = std::sqrt(low * high);
        (wholeUnitDb(middle) < spec::wholeUnitAt20kHzDb ? low : high) = middle;
    }
    return std::sqrt(low * high);
}

} // namespace detail

// Full device (S1-S6) at the default 0 ohm source: passive network, amplifier calibration, S6.
inline double deviceResponseDb(const Controls &c, TapSet taps, Load load, double hz) {
    const double passive = std::abs(detail::rawGain(c, taps, load, 0.0, hz)) *
                           spec::interstageStepUp * amplifierClosedLoopGain(load);
    static std::map<std::pair<double, double>, double> cornerByLoad; // solved once per load
    auto corner = cornerByLoad.find({load.ohms, load.farads});
    if (corner == cornerByLoad.end())
        corner = cornerByLoad
                     .emplace(std::make_pair(load.ohms, load.farads),
                              detail::s6HighCornerHz(Controls{}, TapSet::v1, load))
                     .first;
    const double highCornerHz = corner->second;
    const double highPass = hz / std::hypot(hz, spec::s6LowCornerHz);
    const double lowPass = 1.0 / std::hypot(1.0, hz / highCornerHz);
    return 20.0 * std::log10(passive * highPass * lowPass);
}

} // namespace pullteq_reference
