#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

// Dial laws of the LF BOOST and LF ATTEN pots (E16 and E12), wired as two-terminal variable
// resistors (manual parts list, SVC-2 p5), and of the HF BOOST (E2), HF ATTEN (E8) and BANDWIDTH
// (E5) pots.
namespace analog::pullteq_pa1::audio_taper {

using DialTable = std::array<double, 11>; // value at dials 0 to 10

// FITTED to the secondary reference (2026-12-20): effective resistance at each
// dial number, not a measured pot. The spec's pots are 10 kOhm and 100 kOhm "Audio" taper.
inline constexpr DialTable lfBoostOhms{0.0,
                                       19.146633998593515,
                                       78.82324425687318,
                                       284.32151269089917,
                                       848.2808518053125,
                                       2131.9610724770764,
                                       4586.172418838708,
                                       8354.013392161147,
                                       13006.090488501475,
                                       17008.328344244244,
                                       18740.062721230974};
inline constexpr DialTable lfAttenOhms{0.0,
                                       123.06593261765092,
                                       424.62403030621437,
                                       1312.4087159999722,
                                       3311.620137768847,
                                       7150.627229181269,
                                       13285.261790230159,
                                       21482.118639048655,
                                       30156.635146833683,
                                       37110.94488770116,
                                       39871.615118429814};

// HF ATTEN (E8): wiper position from N_X (0) to N_M (1). FITTED in the same way to every measured
// high-cut position of the three frequencies together; both ends are exact. The spec's pot is
// linear.
inline constexpr DialTable hfAttenFractions{0.0,
                                            0.11858630357538227,
                                            0.24131288789857752,
                                            0.36335873858269474,
                                            0.483720454947527,
                                            0.602179243200273,
                                            0.6833170853364154,
                                            0.7651617442911391,
                                            0.8433173488055021,
                                            0.9219524026536715,
                                            1.0};

// HF BOOST (E2): wiper position from N_X (0) to N_M (1), FITTED in the same way.
inline constexpr DialTable hfBoostFractions{0.0,
                                            0.09565116620676006,
                                            0.19651947575451068,
                                            0.2982994532710781,
                                            0.3967455018551671,
                                            0.4991956953791739,
                                            0.5995808240368495,
                                            0.6991258595706097,
                                            0.8005392429644155,
                                            0.8994333183165084,
                                            1.0};

// BANDWIDTH (E5): share of the pot's resistance in circuit at mid travel, FITTED (linear: 0.5).
inline constexpr double bandwidthHalfTravel = 0.5608353434592961;

// Slope at an end of the track from the chord next to it and the one after: the three-point
// formula, held between 0 and 3 chords so the curve cannot overshoot.
constexpr double endSlope(double nearest, double next) noexcept {
    return std::clamp(1.5 * nearest - 0.5 * next, 0.0, 3.0 * nearest);
}

// Slopes of a monotone cubic interpolant (Fritsch-Carlson, harmonic mean of the neighbouring
// chords): no overshoot between dials and no corner at a dial. The tables must not fall.
constexpr DialTable monotoneSlopes(const DialTable &values) noexcept {
    DialTable slopes{};
    constexpr std::size_t last = std::tuple_size_v<DialTable> - 1;
    for (std::size_t i = 1; i < last; ++i) {
        const double below = values[i] - values[i - 1];
        const double above = values[i + 1] - values[i];
        if (below > 0.0 && above > 0.0)
            slopes[i] = 2.0 * below * above / (below + above);
    }
    slopes[0] = endSlope(values[1] - values[0], values[2] - values[1]);
    slopes[last] = endSlope(values[last] - values[last - 1], values[last - 1] - values[last - 2]);
    return slopes;
}

inline constexpr DialTable lfBoostSlopes = monotoneSlopes(lfBoostOhms);
inline constexpr DialTable lfAttenSlopes = monotoneSlopes(lfAttenOhms);
inline constexpr DialTable hfBoostSlopes = monotoneSlopes(hfBoostFractions);
inline constexpr DialTable hfAttenSlopes = monotoneSlopes(hfAttenFractions);

// Table value at a dial position; positions outside 0 to 10 are clamped.
constexpr double valueAtDial(const DialTable &values, const DialTable &slopes,
                             double dial) noexcept {
    const double clamped = std::clamp(dial, 0.0, static_cast<double>(values.size() - 1));
    const std::size_t below = std::min(static_cast<std::size_t>(clamped), values.size() - 2);
    const double t = clamped - static_cast<double>(below);
    const double u = 1.0 - t;
    return values[below] * (1.0 + 2.0 * t) * u * u + slopes[below] * t * u * u +
           values[below + 1] * t * t * (3.0 - 2.0 * t) - slopes[below + 1] * t * t * u;
}

// Parabola through 0, bandwidthHalfTravel and 1 at travel 0, 0.5 and 1.
constexpr double bandwidthFraction(double travel) noexcept {
    constexpr double bend = 4.0 * bandwidthHalfTravel - 2.0;
    return travel * (1.0 + bend * (1.0 - travel));
}

} // namespace analog::pullteq_pa1::audio_taper
