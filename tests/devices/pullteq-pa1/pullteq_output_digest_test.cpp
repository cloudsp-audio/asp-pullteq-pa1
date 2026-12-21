// Regression digests of the Pullteq P-A1 output (plan task S1-T05: "bit-identical outputs after
// formatting"). They lock behavior; they are not accuracy tests. Any intended change to the core
// output needs a new golden file, stored by dsp-tester from a passing build.
//  - output_digest.txt: the default build (AmpVariant::StaticLoop, S6 transformer), baseline
//    stored 2026-12-19 from the core refitted to the reference plugin (approved sound change)
//    (earlier baselines: 2026-11-13, S4-S6).
//  - output_digest_lineargain.txt: AmpVariant::LinearGain, the first build. These are the
//    original golden values and must never change: S4-S6 promises that variant reproduces the
//    old output bit for bit.
#include "common/DeviceHarness.h"
#include "devices/pullteq-pa1/PullteqConfig.h"
#include "devices/pullteq-pa1/PullteqPa1.h"
#include "devices/pullteq-pa1/PullteqParameters.h"

#include <catch2/catch_test_macros.hpp>

#include <bit>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using analog::pullteq_pa1::AmpVariant;
using analog::pullteq_pa1::HfTapSet;
using analog::pullteq_pa1::PullteqConfig;
using analog::pullteq_pa1::PullteqPa1;
using analog_test::Buffer;

namespace {

constexpr int kMaxBlockSize = 2048;
constexpr std::uint64_t kDigestSeed = 0x5EEDD16E57ull;

// The parameter defaults when the golden digests were recorded. Set explicitly (2026-11-26) so the
// digests lock the core's output, not its defaults, which changed by owner decision D-071.
const std::vector<std::pair<std::string_view, double>> kRecordedBaseControls{
    {"lf_freq", 100.0}, {"hf_boost_freq", 10000.0}, {"hf_bandwidth", 5.0}, {"hf_atten_freq", 20000.0}};

struct DigestCase {
    const char *label;
    HfTapSet taps;
    std::vector<std::pair<std::string_view, double>> parameters;
};

std::vector<DigestCase> digestCases() {
    return {
        {"flat", HfTapSet::v1, {}},
        {"lf20_boost8_atten4", HfTapSet::v1, {{"lf_freq", 20.0}, {"lf_boost", 8.0}, {"lf_atten", 4.0}}},
        {"hf10k_boost7_bw2_atten5_at5k",
         HfTapSet::v1,
         {{"hf_boost", 7.0}, {"hf_bandwidth", 2.0}, {"hf_atten", 5.0}, {"hf_atten_freq", 5000.0}}},
        {"hf16k_boost10_tapsV1Vw", HfTapSet::v1Vw, {{"hf_boost_freq", 16000.0}, {"hf_boost", 10.0}}},
        {"key_out_dials_up", HfTapSet::v1,
         {{"eq_in", 0.0}, {"lf_boost", 10.0}, {"hf_boost", 10.0}, {"hf_atten", 10.0}}},
    };
}

std::uint64_t fnv1a(const Buffer &buffer) {
    std::uint64_t hash = 0xCBF29CE484222325ull;
    for (const analog_test::Channel &channel : buffer)
        for (const float sample : channel) {
            const auto bits = std::bit_cast<std::uint32_t>(sample);
            for (int byte = 0; byte < 4; ++byte) {
                hash ^= (bits >> (8 * byte)) & 0xFFu;
                hash *= 0x100000001B3ull;
            }
        }
    return hash;
}

std::string withoutCarriageReturns(std::string text) {
    std::erase(text, '\r');
    return text;
}

void checkDigest(AmpVariant variant, const char *name) {
    std::ostringstream digest;
    for (const DigestCase &digestCase : digestCases())
        for (const double sampleRate : {48000.0, 96000.0}) {
            PullteqPa1 device(
                PullteqConfig{.hfTapSet = digestCase.taps, .ampVariant = variant});
            for (const auto &[id, value] : kRecordedBaseControls)
                REQUIRE(device.setParameter(id, value));
            for (const auto &[id, value] : digestCase.parameters)
                REQUIRE(device.setParameter(id, value));
            device.prepare(sampleRate, kMaxBlockSize, 2);
            const Buffer input = analog_test::programSignal(sampleRate, 2, kDigestSeed);
            const Buffer output = analog_test::render(
                device, input, analog_test::fixedSchedule(analog_test::lengthOf(input), 64));
            digest << digestCase.label << "_" << sampleRate << "hz " << std::hex << std::setw(16)
                   << std::setfill('0') << fnv1a(output) << std::dec << '\n';
        }

    const std::filesystem::path outputDir = ANALOG_TEST_OUTPUT_DIR;
    std::filesystem::create_directories(outputDir);
    const std::filesystem::path currentPath = outputDir / (std::string("pullteq_") + name + ".txt");
    std::ofstream(currentPath, std::ios::binary) << digest.str();

    const std::filesystem::path goldenPath =
        std::filesystem::path(ANALOG_TEST_GOLDEN_DIR) / "pullteq-pa1" / (std::string(name) + ".txt");
    std::ifstream golden(goldenPath, std::ios::binary);
    if (!golden)
        SKIP("No golden digest yet; dsp-tester stores one from a passing build at "
             << goldenPath.string());
    const std::string expected(std::istreambuf_iterator<char>(golden), {});
    INFO("current digest written to " << currentPath.string());
    CHECK(withoutCarriageReturns(expected) == digest.str());
}

} // namespace

TEST_CASE("pullteq_output_digest: default output matches the stored golden digest", "[digest]") {
    checkDigest(AmpVariant::StaticLoop, "output_digest");
}

TEST_CASE("pullteq_output_digest: LinearGain variant is bit-identical to the first build",
          "[digest]") {
    checkDigest(AmpVariant::LinearGain, "output_digest_lineargain");
}
