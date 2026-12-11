// Parameter API and stress tests of PullteqPa1: clamping, unknown IDs, and 200000 samples with
// every parameter changing every block.
#include "common/DeviceHarness.h"
#include "devices/pullteq-pa1/PullteqPa1.h"
#include "devices/pullteq-pa1/PullteqParameters.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <string_view>
#include <utility>

using analog::pullteq_pa1::parameterCount;
using analog::pullteq_pa1::parameterInfo;
using analog::pullteq_pa1::PullteqPa1;
using analog_test::Buffer;
using analog_test::Rng;

namespace {

constexpr double kRate = 48000.0;
constexpr int kBlock = 64;
constexpr std::size_t kStressSamples = 200000;
// Far outside any range, so clamping is the only way the two renders can agree.
constexpr double kHuge = 1.0e9;

// Mid-range values that make every parameter audible, so a clamp to the wrong end shows.
void setAudibleBaseline(PullteqPa1 &device) {
    for (const auto &[id, value] :
         {std::pair<std::string_view, double>{"lf_freq", 60.0}, {"lf_boost", 6.0}, {"lf_atten", 4.0},
          {"hf_boost_freq", 8000.0}, {"hf_boost", 6.0}, {"hf_bandwidth", 3.0}, {"hf_atten", 6.0},
          {"hf_atten_freq", 10000.0}, {"eq_in", 1.0}})
        REQUIRE(device.setParameter(id, value));
}

// One second of noise through the device after the given parameter value was set; the device
// moves from its defaults to the targets through the parameter smoothing, as in a host.
Buffer renderWithParameter(std::string_view id, double value) {
    PullteqPa1 device;
    device.prepare(kRate, 512, 1);
    setAudibleBaseline(device);
    REQUIRE(device.setParameter(id, value));
    Rng rng(0xC1A3);
    Buffer input(1, analog_test::Channel(static_cast<std::size_t>(kRate)));
    for (float &sample : input[0])
        sample = static_cast<float>(rng.uniform(-0.1, 0.1));
    return analog_test::render(device, input,
                               analog_test::fixedSchedule(input[0].size(), kBlock));
}

} // namespace

TEST_CASE("pullteq api: out-of-range values are clamped to the range ends", "[api]") {
    for (std::size_t index = 0; index < parameterCount; ++index) {
        const auto &info = parameterInfo[index];
        INFO("parameter " << info.id);
        const Buffer atMinimum = renderWithParameter(info.id, info.minimum);
        const Buffer atMaximum = renderWithParameter(info.id, info.maximum);
        REQUIRE_FALSE(analog_test::bitIdentical(atMinimum, atMaximum));

        CHECK(analog_test::bitIdentical(renderWithParameter(info.id, info.minimum - kHuge), atMinimum));
        CHECK(analog_test::bitIdentical(renderWithParameter(info.id, info.maximum + kHuge), atMaximum));
        CHECK(analog_test::bitIdentical(renderWithParameter(info.id, -std::numeric_limits<double>::max()),
                                        atMinimum));
        CHECK(analog_test::bitIdentical(renderWithParameter(info.id, std::numeric_limits<double>::max()),
                                        atMaximum));
    }
}

TEST_CASE("pullteq api: known ids are accepted, unknown ids return false", "[api]") {
    PullteqPa1 device;
    device.prepare(kRate, 512, 2);
    for (const auto &info : parameterInfo) {
        INFO("parameter " << info.id);
        CHECK(device.setParameter(info.id, info.defaultValue));
    }
    for (const std::string_view id :
         {"", " ", "lf_freq ", "LF_FREQ", "lf", "lfboost", "hf_cut", "in_out", "x_bypass", "x_mix",
          "generatorOhms", "unknown.id"}) {
        INFO("id '" << id << "'");
        CHECK_FALSE(device.setParameter(id, 1.0));
        CHECK_FALSE(device.setParameter(id, kHuge));
    }
}

TEST_CASE("pullteq api: infinite values never corrupt the output", "[api]") {
    for (const auto &info : parameterInfo)
        for (const double value : {std::numeric_limits<double>::infinity(),
                                   -std::numeric_limits<double>::infinity()}) {
            INFO("parameter " << info.id << " value " << value);
            PullteqPa1 device;
            device.prepare(kRate, 512, 1);
            setAudibleBaseline(device);
            device.setParameter(info.id, value);
            Rng rng(0xC1A3);
            Buffer input(1, analog_test::Channel(static_cast<std::size_t>(kRate)));
            for (float &sample : input[0])
                sample = static_cast<float>(rng.uniform(-0.1, 0.1));
            const Buffer out = analog_test::render(
                device, input, analog_test::fixedSchedule(input[0].size(), kBlock));
            CHECK(analog_test::allFinite(out));
            CHECK(device.getStageResetCount() == 0u);
        }
}

TEST_CASE("pullteq api: NaN is not stored as a parameter value", "[api]") {
    const Buffer reference = renderWithParameter("lf_boost", 6.0);
    PullteqPa1 device;
    device.prepare(kRate, 512, 1);
    setAudibleBaseline(device);
    for (const auto &info : parameterInfo)
        device.setParameter(info.id, std::numeric_limits<double>::quiet_NaN());
    Rng rng(0xC1A3);
    Buffer input(1, analog_test::Channel(static_cast<std::size_t>(kRate)));
    for (float &sample : input[0])
        sample = static_cast<float>(rng.uniform(-0.1, 0.1));
    const Buffer out = analog_test::render(device, input,
                                           analog_test::fixedSchedule(input[0].size(), kBlock));
    CHECK(analog_test::allFinite(out));
    CHECK(analog_test::bitIdentical(out, reference));
    CHECK(device.getStageResetCount() == 0u);
}

TEST_CASE("pullteq api: 200000-sample stress with parameters changing every block", "[api]") {
    for (const double rate : {48000.0, 96000.0}) {
        for (const int channels : {1, 2}) {
            INFO("rate " << rate << ", channels " << channels);
            PullteqPa1 device;
            device.prepare(rate, kBlock, channels);
            Rng rng(0x57E55 + static_cast<std::uint64_t>(rate));
            Buffer buffer(static_cast<std::size_t>(channels), analog_test::Channel(kBlock));
            float *pointers[2] = {buffer[0].data(), channels > 1 ? buffer[1].data() : nullptr};
            bool allFinite = true;
            double peak = 0.0;
            for (std::size_t done = 0; done < kStressSamples; done += kBlock) {
                for (const auto &info : parameterInfo) {
                    // Draw a little beyond the range so clamping is exercised too.
                    const double span = info.maximum - info.minimum;
                    device.setParameter(info.id, rng.uniform(info.minimum - 0.1 * span,
                                                             info.maximum + 0.1 * span));
                }
                for (auto &channel : buffer)
                    for (float &sample : channel)
                        sample = static_cast<float>(rng.uniform(-1.0, 1.0));
                device.process(pointers, channels, kBlock);
                for (const auto &channel : buffer)
                    for (const float sample : channel) {
                        allFinite = allFinite && std::isfinite(sample);
                        peak = std::max(peak, std::abs(static_cast<double>(sample)));
                    }
            }
            INFO("peak output " << peak);
            CHECK(allFinite);
            CHECK(device.getStageResetCount() == 0u);
            // Loose sanity bound (+34 dBFS) for a 0 dBFS noise input; the largest network gain is about +22 dB.
            CHECK(peak < 50.0);
        }
    }
}
