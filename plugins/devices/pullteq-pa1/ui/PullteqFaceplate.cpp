#include "PullteqFaceplate.h"
#include "ui/topbar/InputLog.h"

#include <algorithm>
#include <utility>

namespace {

constexpr float knobHitRadius = 36.0f;
constexpr float ledHitRadius = 24.0f;
constexpr float powerOffDegrees = 45.0f;
constexpr float switchOutDegrees = -180.0f;
constexpr int readoutHeight = 20;

} // namespace

juce::Rectangle<int> PullteqFaceplate::readoutBoundsFor(const PullteqControl &anchor) {
  const int width = juce::roundToInt(anchor.radius() * 2.0f);
  const int centreY = anchor.getBounds().getCentreY();
  const int radius = juce::roundToInt(anchor.radius());
  const int belowY = centreY + radius;
  const int aboveY = centreY - radius - readoutHeight;
  const int y = std::clamp(anchor.readoutAbove ? aboveY : belowY, 0,
                           PullteqFaceplate::height - readoutHeight);
  const int x = std::clamp(anchor.getBounds().getCentreX() - width / 2, 0,
                           PullteqFaceplate::width - width);
  return {x, y, width, readoutHeight};
}

PullteqFaceplate::PullteqFaceplate(juce::AudioProcessorValueTreeState &state,
                                 const analog::topbar::Theme &themeToUse)
    : apvts(state), theme(themeToUse), plate(*art), readout(theme) {
  setOpaque(true);
  setSize(width, height);

  addDial({270, 78}, "lf_boost", false);
  addDial({410, 78}, "lf_atten", false);
  addDial({590, 78}, "hf_boost", false);
  addDial({730, 78}, "hf_atten", false);
  addDial({500, 205}, "hf_bandwidth", true);
  addSelector({350, 205}, "lf_freq", PullteqArt::Part::knobParam, {-45, -15, 15, 45},
              false, true);
  addSelector({650, 205}, "hf_boost_freq", PullteqArt::Part::knobParam,
              {-90, -60, -30, 0, 30, 60, 90}, true, true);
  addSelector({855, 78}, "hf_atten_freq", PullteqArt::Part::knobAttenuationSelect,
              {-30, 0, 30}, false);
  addToggles();
  addChildComponent(readout);
}

void PullteqFaceplate::prepareForScale(double physicalScale) {
  plate.useScale(physicalScale);
}

void PullteqFaceplate::paint(juce::Graphics &g) {
  const double physicalScale = static_cast<double>(g.getInternalContext().getPhysicalPixelScaleFactor());
  plate.useScale(physicalScale);
  const auto &current = plate.plate();
  g.fillAll(current.edgeColour);
  // Drawn 1:1 in device pixels: no resampling of the cached plate.
  const juce::Graphics::ScopedSaveState state(g);
  g.addTransform(
      juce::AffineTransform::scale(static_cast<float>(1.0 / physicalScale)));
  g.drawImageAt(current.image, 0, 0);
}

void PullteqFaceplate::addControl(std::unique_ptr<PullteqControl> control) {
  control->setReadoutCallback(
      [this](const PullteqControl &anchor, const juce::String &text) {
        if (typeInBox != nullptr)
          return;
        ANALOG_UI_INPUT_LOG(text.isEmpty() ? juce::String("readout HIDE") : "readout SHOW '" + text + "'");
        if (text.isEmpty())
          readout.hide();
        else
          readout.show(readoutBoundsFor(anchor), text);
      });
  control->setTypeInCallback([this](PullteqControl &anchor) { openTypeIn(anchor); });
  addAndMakeVisible(*control);
  controls.push_back(std::move(control));
}

void PullteqFaceplate::addDial(juce::Point<int> centre, const char *parameterId,
                              bool readoutAbove) {
  auto dial = std::make_unique<DialKnob>(
      *art, centre, apvts.getParameter(parameterId));
  dial->readoutAbove = readoutAbove;
  addControl(std::move(dial));
}

void PullteqFaceplate::addSelector(juce::Point<int> centre, const char *parameterId,
                               PullteqArt::Part part,
                               std::vector<float> angles, bool mirrored,
                               bool readoutAbove) {
  auto selector = std::make_unique<SelectorKnob>(
      *art, centre, apvts.getParameter(parameterId), part, std::move(angles),
      mirrored);
  selector->readoutAbove = readoutAbove;
  addControl(std::move(selector));
}

void PullteqFaceplate::addToggles() {
  // x_bypass true means bypassed, which is Power OFF: dragging Power up sets
  // it true (OFF, knob turns right), down false (ON, knob turns left).
  // eq_in is the In/Out switch, the one control with its own direction: up
  // sets IN (0 degrees), down sets OUT (-180 degrees).
  power = std::make_unique<ToggleState>(apvts.getParameter("x_bypass"), false);
  eqIn = std::make_unique<ToggleState>(apvts.getParameter("eq_in"), true);
  const PullteqArt &images = *art;
  const auto onOff = [](bool bypassed) {
    return juce::String(bypassed ? "OFF" : "ON");
  };

  addControl(std::make_unique<ToggleControl>(
      images, juce::Point<int>{855, 205}, knobHitRadius, *power,
      [](const ToggleControl &self, juce::Graphics &g, float bypassed) {
        self.drawPart(g, PullteqArt::Part::knobPower, bypassed * powerOffDegrees);
      },
      onOff, ToggleControl::Drag::UpSetsTrue, ToggleControl::Motion::Rotate));

  // At rest exactly one LED image is drawn, as before; mid-fade the lit
  // image is laid over the dark one.
  addControl(std::make_unique<ToggleControl>(
      images, juce::Point<int>{815, 140}, ledHitRadius, *power,
      [](const ToggleControl &self, juce::Graphics &g, float bypassed) {
        const float lit = 1.0f - bypassed;
        if (lit < 1.0f)
          self.drawPart(g, PullteqArt::Part::ledOff, 0.0f);
        if (lit > 0.0f)
          self.drawPart(g, PullteqArt::Part::ledOn, 0.0f, false, lit);
      },
      onOff, ToggleControl::Drag::None, ToggleControl::Motion::Fade));

  addControl(std::make_unique<ToggleControl>(
      images, juce::Point<int>{225, 205}, knobHitRadius, *eqIn,
      [](const ToggleControl &self, juce::Graphics &g, float in) {
        self.drawPart(g, PullteqArt::Part::switchLever,
                      in >= 0.5f ? 0.0f : switchOutDegrees);
      },
      [](bool in) { return juce::String(in ? "IN" : "OUT"); },
      ToggleControl::Drag::UpSetsTrue));
}

void PullteqFaceplate::openTypeIn(PullteqControl &control) {
  auto *parameter = control.typeInParameter();
  if (parameter == nullptr || typeInBox != nullptr)
    return;
  ANALOG_UI_INPUT_LOG("openTypeIn");
  readout.hide();
  typeInAnchor = &control;
  const juce::Component::SafePointer<PullteqFaceplate> self(this);
  typeInBox = std::make_unique<analog::topbar::ValueEntryBox>(
      theme, analog::topbar::displayText(*parameter),
      [self, parameter](bool accepted, const juce::String &text) {
        if (self == nullptr)
          return;
        if (accepted)
          analog::topbar::applyTypedText(*parameter, text);
        self->closeTypeInLater();
      });
  typeInBox->setBounds(readoutBoundsFor(control));
  addAndMakeVisible(*typeInBox);
  typeInBox->toFront(true);
  typeInBox->focusAndSelectAll();
}

void PullteqFaceplate::closeTypeInLater() {
  const juce::Component::SafePointer<PullteqFaceplate> self(this);
  juce::MessageManager::callAsync([self] {
    if (self == nullptr)
      return;
    ANALOG_UI_INPUT_LOG("box deleted");
    self->typeInBox.reset();
    if (self->typeInAnchor != nullptr)
      self->typeInAnchor->refreshReadout();
  });
}
