#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

// Resistance law of the LF BOOST and LF ATTEN pots: Allen-Bradley "Audio" taper, wired as
// two-terminal variable resistors (manual parts list, SVC-2 p5).
namespace analog::pullteq_pa1::audio_taper {

struct TaperKnot {
    double rotation; // 0 = fully counter-clockwise, 1 = fully clockwise
    double fraction; // of the pot's resistance, wiper to the counter-clockwise end
};

// Taper A of the hot-molded element, read by eye from the "Tapers" chart of the Clarostat
// (ex Allen-Bradley) MOD POT Series 70 catalog, PDF page 6; reading error about 1 % of full
// resistance. NOT a measured pot of the modelled hardware (see the spec): that the 1960s Type J
// part follows this later chart is assumed. The first and last knots are the dead ends of the
// track.
inline constexpr std::array<TaperKnot, 12> knots{{{0.00, 0.000},
                                                  {0.10, 0.000},
                                                  {0.20, 0.002},
                                                  {0.30, 0.010},
                                                  {0.40, 0.042},
                                                  {0.50, 0.100},
                                                  {0.60, 0.230},
                                                  {0.70, 0.450},
                                                  {0.80, 0.700},
                                                  {0.90, 0.930},
                                                  {0.93, 1.000},
                                                  {1.00, 1.000}}};

// NOT hardware data: how far each knob's pointer sits ahead of its pot's rotation, in dial
// divisions (one division = 10 % of the rotation). Nobody has published the pointer alignment;
// with these two values the chart curve reproduces reference plugin A's measurements
// (the reference capture of 2026-11-28) within 0.55 dB at every dial number, apart from
// the full-scale difference at the 100 cps position. One value per knob, no per-dial correction.
inline constexpr double lfBoostPointerLeadDials = 0.40;
inline constexpr double lfAttenPointerLeadDials = 0.75;
inline constexpr double dialsPerRotation = 10.0;

// Slopes of a monotone cubic interpolant (Fritsch-Carlson, harmonic mean of the neighbouring
// chords): no overshoot between knots and no corner at a knot. Both ends of the track are flat.
constexpr std::array<double, knots.size()> monotoneSlopes() noexcept {
    std::array<double, knots.size()> slopes{};
    for (std::size_t i = 1; i + 1 < knots.size(); ++i) {
        const double widthBelow = knots[i].rotation - knots[i - 1].rotation;
        const double widthAbove = knots[i + 1].rotation - knots[i].rotation;
        const double chordBelow = (knots[i].fraction - knots[i - 1].fraction) / widthBelow;
        const double chordAbove = (knots[i + 1].fraction - knots[i].fraction) / widthAbove;
        if (chordBelow <= 0.0 || chordAbove <= 0.0)
            continue;
        const double weightBelow = 2.0 * widthAbove + widthBelow;
        const double weightAbove = widthAbove + 2.0 * widthBelow;
        slopes[i] =
            (weightBelow + weightAbove) / (weightBelow / chordBelow + weightAbove / chordAbove);
    }
    return slopes;
}

inline constexpr std::array<double, knots.size()> knotSlopes = monotoneSlopes();

// Fraction of the pot's resistance at a rotation in [0, 1]; values outside are clamped.
constexpr double resistanceFraction(double rotation) noexcept {
    const double clamped = std::clamp(rotation, 0.0, 1.0);
    std::size_t upper = 1;
    while (upper + 1 < knots.size() && clamped > knots[upper].rotation)
        ++upper;
    const TaperKnot &below = knots[upper - 1];
    const TaperKnot &above = knots[upper];
    const double width = above.rotation - below.rotation;
    const double t = (clamped - below.rotation) / width;
    const double u = 1.0 - t;
    return below.fraction * (1.0 + 2.0 * t) * u * u + knotSlopes[upper - 1] * width * t * u * u +
           above.fraction * t * t * (3.0 - 2.0 * t) - knotSlopes[upper] * width * t * t * u;
}

constexpr double resistanceFractionAtDial(double dial, double pointerLeadDials) noexcept {
    return resistanceFraction((dial + pointerLeadDials) / dialsPerRotation);
}

} // namespace analog::pullteq_pa1::audio_taper
