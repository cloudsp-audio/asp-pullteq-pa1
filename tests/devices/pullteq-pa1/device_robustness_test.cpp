// Plan pullteq-pa1-S1-T04, harness device_robustness on PullteqPa1.
#include "common/DeviceHarness.h"
#include "components/DeviceProcessor.h"
#include "devices/pullteq-pa1/PullteqConfig.h"
#include "devices/pullteq-pa1/PullteqPa1.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <limits>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>

using analog::DeviceProcessor;
using analog::pullteq_pa1::PullteqConfig;
using analog::pullteq_pa1::PullteqPa1;

static_assert(std::is_abstract_v<DeviceProcessor>);
static_assert(std::has_virtual_destructor_v<DeviceProcessor>);
static_assert(std::is_base_of_v<DeviceProcessor, PullteqPa1>);
static_assert(std::is_final_v<PullteqPa1>);
static_assert(std::is_default_constructible_v<PullteqPa1>);
static_assert(!std::is_convertible_v<PullteqConfig, PullteqPa1>, "constructor must be explicit");
static_assert(noexcept(std::declval<DeviceProcessor &>().reset()));
static_assert(noexcept(std::declval<DeviceProcessor &>().process(nullptr, 0, 0)));
static_assert(noexcept(std::declval<DeviceProcessor &>().setParameter(std::string_view{}, 0.0)));
static_assert(noexcept(std::declval<const DeviceProcessor &>().getLatencySamples()));
static_assert(noexcept(std::declval<const DeviceProcessor &>().getTailSamples()));
static_assert(noexcept(std::declval<const DeviceProcessor &>().getStageResetCount()));
static_assert(std::is_same_v<decltype(std::declval<const DeviceProcessor &>().getStageResetCount()),
                             std::uint64_t>);

namespace {

analog_test::DeviceUnderTest pullteqUnderTest(PullteqConfig config) {
    analog_test::DeviceUnderTest dut;
    dut.make = [config] { return std::make_unique<PullteqPa1>(config); };
    dut.numChannels = 2;
    // spec §5 "Channel differences": mono device, both channels identical.
    dut.channelsSymmetric = true;
    // S1 has no noise source; the noise floor is the x_noise extra, outside the device (spec §5).
    dut.silenceMaxAbs = 0.0f;
    return dut;
}

} // namespace

TEST_CASE("device_robustness: pullteq-pa1, default config", "[device_robustness]") {
    analog_test::runDeviceRobustness(pullteqUnderTest(PullteqConfig{}));
}

TEST_CASE("device_robustness: pullteq-pa1, 600 ohm generator", "[device_robustness]") {
    analog_test::runDeviceRobustness(pullteqUnderTest(PullteqConfig{.generatorOhms = 600.0}));
}

TEST_CASE("device_robustness: pullteq-pa1 reports latency and tail", "[device_robustness]") {
    for (const double rg : {0.0, 600.0}) {
        INFO("generatorOhms " << rg);
        PullteqPa1 device(PullteqConfig{.generatorOhms = rg});
        device.prepare(48000.0, 512, 2);
        CHECK(device.getLatencySamples() == 0);
        // Measured ring-down of the network at extreme settings is 124 ms; at most 1 s.
        CHECK(device.getTailSamples() >= static_cast<int>(0.124 * 48000.0));
        CHECK(device.getTailSamples() <= 48000);
        CHECK(device.getStageResetCount() == 0u);
    }
}

TEST_CASE("device_robustness: pullteq-pa1 rejects unknown parameter ids", "[device_robustness]") {
    const std::string_view ids[] = {"",         "x_bypass",  "x_mix",  "x_trim_in",
                                    "lf_boost ", "hf_cut",    "in_out", "generatorOhms",
                                    "S1",       "unknown.id"};
    const double values[] = {0.0, 1.0, -1e9, 1e9, std::numeric_limits<double>::quiet_NaN()};
    const analog_test::DeviceUnderTest dut = pullteqUnderTest(PullteqConfig{});
    const auto device = analog_test::makePrepared(dut, 48000.0, 2);
    for (const std::string_view id : ids)
        for (const double value : values) {
            INFO("id '" << id << "' value " << value);
            CHECK_FALSE(device->setParameter(id, value));
        }

    const analog_test::Buffer input = analog_test::programSignal(48000.0, 2, 7);
    const analog_test::BlockSchedule schedule =
        analog_test::fixedSchedule(input.front().size(), 64);
    const analog_test::Buffer afterAttempts = analog_test::render(*device, input, schedule);
    const analog_test::Buffer fresh =
        analog_test::render(*analog_test::makePrepared(dut, 48000.0, 2), input, schedule);
    INFO("rejected setParameter calls must not change the output");
    CHECK(analog_test::bitIdentical(fresh, afterAttempts));
}


// Report only (never fails on the residual): the harness check "silence after tail" demands an
// exact 0; the S6 high-pass decays as exp(-t / 66 ms) and a float output only reaches 0 after
// about 7 s. This prints the residual at the harness's own point (program end + reported tail)
// and where the output first becomes exactly zero, so a limit can be proposed from numbers.
TEST_CASE("device_robustness: pullteq-pa1 silence residual after tail is reported",
          "[silence_report]") {
    using namespace analog_test;
    const DeviceUnderTest dut = pullteqUnderTest(PullteqConfig{});
    for (const double rate : kSampleRates) {
        const auto device = makePrepared(dut, rate, 2);
        const Buffer program = programSignal(rate, 2, 0xC0FFEE);
        const std::size_t tail = static_cast<std::size_t>(device->getTailSamples());
        const std::size_t silentFor = tail + samplesFor(rate, 9.0);
        Buffer input;
        for (std::size_t c = 0; c < 2; ++c)
            input.push_back(concat({program[c], silence(silentFor)}));
        const Buffer out = render(*device, input, fixedSchedule(lengthOf(input), 64));
        const std::size_t from = lengthOf(program) + tail;
        std::size_t lastNonZero = from;
        for (std::size_t i = from; i < out[0].size(); ++i)
            if (out[0][i] != 0.0f || out[1][i] != 0.0f)
                lastNonZero = i;
        const double peak = maxAbs(out, from);
        WARN("rate " << rate << ": residual after program + tail peaks at " << peak << " ("
                     << gainToDb(std::max(peak, 1e-30)) << " dBFS); output is exactly 0 from "
                     << static_cast<double>(lastNonZero + 1 - from) / rate
                     << " s after the tail");
        CHECK(allFinite(out));
    }
}
