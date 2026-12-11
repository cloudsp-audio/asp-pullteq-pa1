#pragma once

// Drives the real PullteqPa1 with stepped sines and reads back the gain in dB.
#include "devices/pullteq-pa1/PullteqConfig.h"
#include "devices/pullteq-pa1/PullteqPa1.h"
#include "devices/pullteq-pa1/PullteqParameters.h"
#include "devices/pullteq-pa1/PullteqReferenceSolver.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <string_view>
#include <vector>

namespace pullteq_meter {

using analog::pullteq_pa1::AmpVariant;
using analog::pullteq_pa1::HfTapSet;
using analog::pullteq_pa1::PullteqConfig;
using analog::pullteq_pa1::PullteqPa1;
using pullteq_reference::Controls;

inline constexpr double kLevelDbfs = -30.0;
inline constexpr int kBlock = 512;

inline void apply(PullteqPa1 &device, const Controls &c) {
    using namespace analog::pullteq_pa1;
    const auto set = [&device](Parameter parameter, double value) {
        device.setParameter(parameterInfo[parameter].id, value);
    };
    set(lfFreq, c.lfFreqHz);
    set(lfBoost, c.lfBoost);
    set(lfAtten, c.lfAtten);
    set(hfBoostFreq, c.hfBoostFreqHz);
    set(hfBoost, c.hfBoost);
    set(hfBandwidth, c.hfBandwidth);
    set(hfAtten, c.hfAtten);
    set(hfAttenFreq, c.hfAttenFreqHz);
    set(eqIn, c.keyIn ? 1.0 : 0.0);
}

// Parameters are set before prepare(), whose reset() jumps straight to them (no smoothing).
inline std::unique_ptr<PullteqPa1> makeDevice(const Controls &c, HfTapSet taps, double rate,
                                               AmpVariant variant = AmpVariant::StaticLoop) {
    auto device =
        std::make_unique<PullteqPa1>(PullteqConfig{.hfTapSet = taps, .ampVariant = variant});
    apply(*device, c);
    device->prepare(rate, kBlock, 1);
    return device;
}

// Gain in dB at hz: a fresh device runs a sine past its settling time, then a least-squares
// sine/cosine fit over the following whole-ish cycles reads the output amplitude.
inline double measureDb(const Controls &c, HfTapSet taps, double rate, double hz,
                        AmpVariant variant = AmpVariant::StaticLoop,
                        double levelDbfs = kLevelDbfs) {
    const auto device = makeDevice(c, taps, rate, variant);
    const double amplitude = std::pow(10.0, levelDbfs / 20.0);
    const auto settle = static_cast<std::size_t>(std::max(0.25 * rate, 4.0 * rate / hz));
    const auto fitted = static_cast<std::size_t>(std::max(0.15 * rate, 6.0 * rate / hz));
    const double step = 2.0 * std::numbers::pi * hz / rate;

    std::vector<float> block(kBlock);
    double ss = 0, cc = 0, sc = 0, ys = 0, yc = 0;
    for (std::size_t done = 0; done < settle + fitted;) {
        const std::size_t count = std::min<std::size_t>(kBlock, settle + fitted - done);
        for (std::size_t i = 0; i < count; ++i)
            block[i] = static_cast<float>(amplitude * std::sin(step * static_cast<double>(done + i)));
        float *channel = block.data();
        device->process(&channel, 1, static_cast<int>(count));
        for (std::size_t i = 0; i < count; ++i) {
            if (done + i < settle)
                continue;
            const double phase = step * static_cast<double>(done + i);
            const double s = std::sin(phase), k = std::cos(phase), y = block[i];
            ss += s * s;
            cc += k * k;
            sc += s * k;
            ys += y * s;
            yc += y * k;
        }
        done += count;
    }
    const double det = ss * cc - sc * sc;
    const double a = (ys * cc - yc * sc) / det;
    const double b = (yc * ss - ys * sc) / det;
    return 20.0 * std::log10(std::hypot(a, b) / amplitude);
}

inline std::vector<double> logGrid(double lowHz, double highHz, int points) {
    std::vector<double> grid(static_cast<std::size_t>(points));
    for (int i = 0; i < points; ++i)
        grid[static_cast<std::size_t>(i)] =
            lowHz * std::pow(highHz / lowHz, static_cast<double>(i) / (points - 1));
    return grid;
}

} // namespace pullteq_meter
