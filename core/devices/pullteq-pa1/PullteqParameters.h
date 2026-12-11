#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// Spec §3 "Parameter IDs". PROPOSED: the user must confirm this table before the first
// release, after which no ID may change.
namespace analog::pullteq_pa1 {

enum Parameter : std::size_t {
    lfFreq,
    lfBoost,
    lfAtten,
    hfBoostFreq,
    hfBoost,
    hfBandwidth,
    hfAtten,
    hfAttenFreq,
    eqIn,
    parameterCount
};

struct ParameterInfo {
    std::string_view id;
    double minimum;
    double maximum;
    double defaultValue;
};

// Frequencies in Hz, pots as dial positions 0..10, eq_in 0 (Out) or 1 (In).
inline constexpr std::array<ParameterInfo, parameterCount> parameterInfo{{
    {"lf_freq", 20.0, 100.0, 30.0},
    {"lf_boost", 0.0, 10.0, 0.0},
    {"lf_atten", 0.0, 10.0, 0.0},
    {"hf_boost_freq", 3000.0, 16000.0, 8000.0},
    {"hf_boost", 0.0, 10.0, 0.0},
    {"hf_bandwidth", 0.0, 10.0, 0.0},
    {"hf_atten", 0.0, 10.0, 0.0},
    {"hf_atten_freq", 5000.0, 20000.0, 10000.0},
    {"eq_in", 0.0, 1.0, 1.0},
}};

inline constexpr double dialMaximum = 10.0;

} // namespace analog::pullteq_pa1
