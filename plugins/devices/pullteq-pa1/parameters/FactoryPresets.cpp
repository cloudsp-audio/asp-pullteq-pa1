#include "FactoryPresets.h"

#include "PullteqPresetData.h"

#include <algorithm>

namespace analog::pullteq_pa1::shell {

namespace {

// The host program order. Never reorder or remove entries: hosts store program numbers.
// Append new presets at the end. Files in presets/ missing from this list are still embedded and
// follow the listed ones in alphabetical order.
const char *const programOrder[] = {
    "Default.aspreset",
    "Bass/Bass Simple.aspreset",
    "Bass/Bass Girth.aspreset",
    "Bass/Bass DI Warmth.aspreset",
    "Bass/Bass Fingers.aspreset",
    "Bass/Bass Dark Sub.aspreset",
    "Bass/Bass Defined.aspreset",
    "Bass/Bass Round Top.aspreset",
    "Bass/Sub Loop.aspreset",
    "Bass/Bass Dub Dark.aspreset",
    "Bass/Sub Thin Top.aspreset",
    "Drums/Kick Tight.aspreset",
    "Drums/Kick Driven.aspreset",
    "Drums/Kick Click.aspreset",
    "Drums/Snare Fat.aspreset",
    "Drums/Overheads Shine.aspreset",
    "Drums/Overheads Tight.aspreset",
    "Drums/Room Clean.aspreset",
    "Bus/Drum Bus Earth and Air.aspreset",
    "Bus/Drum Bus Excite.aspreset",
    "Bus/Mix Low and Air.aspreset",
    "Bus/Mix Air and Weight.aspreset",
    "Bus/Mix Air.aspreset",
    "Bus/Gentle Polish.aspreset",
    "Vocals/Vocal Forward.aspreset",
    "Vocals/Vocal Lift.aspreset",
    "Vocals/Vocal Sheen.aspreset",
    "Guitar/Electric Bite.aspreset",
    "Guitar/Acoustic Presence.aspreset",
    "Tone/Simple Air.aspreset",
    "Tone/Bright Lift.aspreset",
    "Tone/Sample Cleaner.aspreset",
    "Bass/Bass Low Pair.aspreset",
    "Bus/Master Gloss.aspreset",
    "Bus/Mix Weight and Sheen.aspreset",
    "Drums/Drum Room Crunch.aspreset",
    "Drums/Hat Thin Bright.aspreset",
    "Drums/Kick Deep.aspreset",
    "Drums/Kick Low Pair.aspreset",
    "Drums/Snare Wide Crack.aspreset",
    "Drums/Tom Body.aspreset",
    "Guitar/Distorted Gtr Focus.aspreset",
    "Guitar/Guitar Solo Lift.aspreset",
    "Keys/Upright Piano.aspreset",
    "Tone/Amps Only.aspreset",
    "Tone/Low-End Trick.aspreset",
    "Vocals/Vocal Air Blend.aspreset",
    "Vocals/Vocal Trim and Air.aspreset",
    "Vocals/Vocal Warmth.aspreset",
};

juce::MemoryBlock resourceNamed(const juce::String &fileName) {
    for (int i = 0; i < PullteqPresetData::namedResourceListSize; ++i)
        if (fileName == PullteqPresetData::originalFilenames[i]) {
            int size = 0;
            const char *data =
                PullteqPresetData::getNamedResource(PullteqPresetData::namedResourceList[i], size);
            return juce::MemoryBlock(data, static_cast<size_t>(size));
        }
    return {};
}

std::vector<std::pair<juce::String, juce::MemoryBlock>> buildFactoryPresetFiles() {
    std::vector<std::pair<juce::String, juce::MemoryBlock>> files;
    juce::StringArray listed;
    for (const char *path : programOrder) {
        const juce::String relativePath(path);
        auto bytes = resourceNamed(relativePath.fromLastOccurrenceOf("/", false, false));
        if (bytes.getSize() == 0)
            continue;
        listed.add(relativePath.fromLastOccurrenceOf("/", false, false));
        files.emplace_back(relativePath, std::move(bytes));
    }
    juce::StringArray unlisted;
    for (int i = 0; i < PullteqPresetData::namedResourceListSize; ++i)
        if (!listed.contains(PullteqPresetData::originalFilenames[i]))
            unlisted.add(PullteqPresetData::originalFilenames[i]);
    unlisted.sort(true);
    for (const auto &name : unlisted)
        files.emplace_back(name, resourceNamed(name));
    return files;
}

} // namespace

const std::vector<std::pair<juce::String, juce::MemoryBlock>> &factoryPresetFiles() {
    static const auto files = buildFactoryPresetFiles();
    return files;
}

} // namespace analog::pullteq_pa1::shell
