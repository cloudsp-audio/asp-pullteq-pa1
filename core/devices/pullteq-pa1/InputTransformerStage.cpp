// spec §4 S1: input transformer (Triad HS-56) and 620 ohm termination.
#include "devices/pullteq-pa1/InputTransformerStage.h"

#include "devices/pullteq-pa1/PassiveNetwork.h"

namespace analog::pullteq_pa1 {

analog::transformer::TheveninSource makeInputSource(const PullteqConfig &config) noexcept {
    const analog::transformer::TransformerSourceParams params{config.generatorOhms, inputTurnsRatio,
                                                              inputTerminationOhms};
    return analog::transformer::computeTheveninSource(params);
}

analog::transformer::TheveninSource makeLineLevelSource(const PullteqConfig &config) noexcept {
    analog::transformer::TheveninSource source = makeInputSource(config);
    source.emfGain = inputTurnsRatio * (1.0 + source.seriesOhms / PassiveNetwork::flatInputOhms());
    return source;
}

} // namespace analog::pullteq_pa1
