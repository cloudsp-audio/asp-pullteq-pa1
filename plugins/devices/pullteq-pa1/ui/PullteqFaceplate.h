#pragma once

#include "PullteqArt.h"
#include "PullteqControls.h"
#include "ui/topbar/TopBarFonts.h"
#include "ui/topbar/TopBarTheme.h"
#include "ui/topbar/ValueEntry.h"
#include "ui/topbar/ValueReadout.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>
#include <vector>

// The 1000x276 hardware front: backplate, every knob, switch, the Power knob
// and its LED. Needs only the parameter tree; shared by the full editor and the
// hardware-only editor.
class PullteqFaceplate : public juce::Component {
public:
  static constexpr int width = PullteqArt::backplateWidth;
  static constexpr int height = PullteqArt::backplateHeight;

  PullteqFaceplate(juce::AudioProcessorValueTreeState &state,
                  const analog::topbar::Theme &themeToUse);

  // Builds the backplate for a device scale ahead of the first paint
  // (message thread).
  void prepareForScale(double physicalScale);
  juce::Colour edgeColour() const { return plate.plate().edgeColour; }

  void paint(juce::Graphics &g) override;

private:
  void addControl(std::unique_ptr<PullteqControl> control);
  void addDial(juce::Point<int> centre, const char *parameterId,
               bool readoutAbove = false);
  void addSelector(juce::Point<int> centre, const char *parameterId,
                   PullteqArt::Part part, std::vector<float> angles,
                   bool mirrored, bool readoutAbove = false);
  void addToggles();
  void openTypeIn(PullteqControl &control);
  void closeTypeInLater();
  static juce::Rectangle<int> readoutBoundsFor(const PullteqControl &anchor);

  juce::AudioProcessorValueTreeState &apvts;
  const analog::topbar::Theme theme;
  juce::SharedResourcePointer<PullteqArt> art;
  std::unique_ptr<ToggleState> power;
  std::unique_ptr<ToggleState> eqIn;
  std::vector<std::unique_ptr<PullteqControl>> controls;
  PlateHolder plate;
  analog::topbar::ValueReadout readout;
  std::unique_ptr<analog::topbar::ValueEntryBox> typeInBox;
  juce::Component::SafePointer<PullteqControl> typeInAnchor;
};
