// Plan pullteq-pa1-S1-T03, test pullteq_s1_values.
#include "devices/pullteq-pa1/InputTransformerStage.h"
#include "devices/pullteq-pa1/PullteqConfig.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

using analog::pullteq_pa1::makeInputSource;
using analog::pullteq_pa1::PullteqConfig;
using Catch::Matchers::WithinRel;

namespace {

// spec §4 S1: 620 ohm across the secondary (E1); ideal 1:1 at the 600 ohm strap ([INF]).
// The plan leaves the names of PullteqConfig.h's constants open, so they are checked through
// makeInputSource: the 0 ohm case fixes the ratio, the 600 ohm case fixes the termination.
constexpr double kSpecTerminationOhms = 620.0;
constexpr double kSpecTurnsRatio = 1.0;
// Default generator resistance solved from the reference plugin's measured curves:
// "defaultGeneratorOhms" in design-next-values.json, lab report 2026-12-19 (joint fit). The source
// value is that resistance in parallel with the 620 ohm termination.
constexpr double kSolvedSourceOhms = 7.5823243346255005;
constexpr double kDefaultGeneratorOhms = 7.676200858115766;
// Set by dsp-tester; see s1_source_branch.
constexpr double kRelativeTolerance = 1e-12;

double specEmfGain(double generatorOhms) {
    const double n = kSpecTurnsRatio;
    return n * kSpecTerminationOhms / (n * n * generatorOhms + kSpecTerminationOhms);
}

double specSeriesOhms(double generatorOhms) {
    const double referred = kSpecTurnsRatio * kSpecTurnsRatio * generatorOhms;
    return referred * kSpecTerminationOhms / (referred + kSpecTerminationOhms);
}

} // namespace

static_assert(noexcept(makeInputSource(PullteqConfig{})));

TEST_CASE("pullteq_s1_values: 600 ohm generator matches the spec hand check",
          "[pullteq_s1_values]") {
    const auto source = makeInputSource(PullteqConfig{.generatorOhms = 600.0});
    CHECK_THAT(source.seriesOhms, WithinRel(specSeriesOhms(600.0), kRelativeTolerance));
    CHECK_THAT(source.emfGain, WithinRel(specEmfGain(600.0), kRelativeTolerance));
    INFO("spec §4 S1 and the S2 hand check: about 305 ohm (rounded to whole ohms)");
    CHECK(std::abs(source.seriesOhms - 305.0) <= 0.5);
    const double gainDb = 20.0 * std::log10(source.emfGain);
    INFO("plan S1: about -5.9 dB; measured " << gainDb << " dB");
    CHECK(std::abs(gainDb - (-5.9)) <= 0.05);
}

TEST_CASE("pullteq_s1_values: 0 ohm generator is an ideal unity source", "[pullteq_s1_values]") {
    const auto source = makeInputSource(PullteqConfig{.generatorOhms = 0.0});
    CHECK(source.seriesOhms == 0.0);
    CHECK_THAT(source.emfGain, WithinRel(1.0, kRelativeTolerance));
}

TEST_CASE("pullteq_s1_values: default config is the solved source resistance",
          "[pullteq_s1_values]") {
    CHECK(PullteqConfig{}.generatorOhms == kDefaultGeneratorOhms);
    const auto source = makeInputSource(PullteqConfig{});
    CHECK_THAT(source.seriesOhms, WithinRel(kSolvedSourceOhms, kRelativeTolerance));
    CHECK_THAT(source.emfGain, WithinRel(specEmfGain(kDefaultGeneratorOhms), kRelativeTolerance));
}

TEST_CASE("pullteq_s1_values: generator range follows the closed form", "[pullteq_s1_values]") {
    for (const double rg : {1e-3, 1.0, 50.0, 150.0, 250.0, 600.0, 620.0, 1e3, 1e4, 1e5}) {
        INFO("Rg = " << rg);
        const auto source = makeInputSource(PullteqConfig{.generatorOhms = rg});
        CHECK_THAT(source.seriesOhms, WithinRel(specSeriesOhms(rg), kRelativeTolerance));
        CHECK_THAT(source.emfGain, WithinRel(specEmfGain(rg), kRelativeTolerance));
    }
}
