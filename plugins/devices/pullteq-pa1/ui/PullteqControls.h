#pragma once

#include "ParamLink.h"
#include "PullteqArt.h"
#include "ui/topbar/ControlMotion.h"
#include "ui/topbar/KnobGesture.h"

#include <functional>
#include <vector>

// Base of every moving element: an 80x80 logical canvas centred on a manifest
// position.
class PullteqControl : public juce::Component {
public:
  using ReadoutCallback =
      std::function<void(const PullteqControl &, const juce::String &)>;

  PullteqControl(const PullteqArt &artToUse, juce::Point<int> centre,
                float hitRadius);

  bool hitTest(int x, int y) override;
  void mouseEnter(const juce::MouseEvent &) override {
    pointerOver = true;
    showReadout();
  }
  void mouseExit(const juce::MouseEvent &) override {
    pointerOver = false;
    hideReadoutUnlessDragging();
  }

  void setReadoutCallback(ReadoutCallback callback) {
    readout = std::move(callback);
  }

  // Asked on double-click; only knobs with a parameter ever ask.
  void setTypeInCallback(std::function<void(PullteqControl &)> callback) {
    typeIn = std::move(callback);
  }
  virtual juce::RangedAudioParameter *typeInParameter() const { return nullptr; }

  // Shows the readout again if the pointer is still over the control (after
  // the type-in box closes).
  void refreshReadout() {
    if (pointerOver)
      showReadout();
  }

  float radius() const { return hitRadius; }
  // True when the value popup sits above the control instead of below it.
  bool readoutAbove = false;

  // Draws a vector part rotated about the canvas centre (0 up, positive
  // clockwise).
  void drawPart(juce::Graphics &g, PullteqArt::Part part, float degrees,
                bool mirrored = false, float opacity = 1.0f) const;

protected:
  void showReadout();
  void hideReadoutUnlessDragging();
  void requestTypeIn();
  virtual juce::String readoutText() const = 0;

  const PullteqArt &art;
  bool dragging = false;
  bool pointerOver = false;
  // True once the mouse has moved enough to begin the host gesture; a plain
  // click or double-click never changes the value.
  bool gestureStarted = false;
  static constexpr int dragStartDistancePx = 5;

private:
  float hitRadius;
  ReadoutCallback readout;
  std::function<void(PullteqControl &)> typeIn;
};

// Free knob: continuous 0..10, -150..+150 degrees. Dragging up turns clockwise.
// Jumps that do not come from the user's drag or wheel (automation, presets,
// typed values, Alt reset) are drawn as a short glide.
class DialKnob : public PullteqControl {
public:
  DialKnob(const PullteqArt &art, juce::Point<int> centre,
           juce::RangedAudioParameter *parameter);

  void paint(juce::Graphics &g) override;
  void mouseDown(const juce::MouseEvent &e) override;
  void mouseDrag(const juce::MouseEvent &e) override;
  void mouseUp(const juce::MouseEvent &e) override;
  void modifierKeysChanged(const juce::ModifierKeys &mods) override;
  void mouseWheelMove(const juce::MouseEvent &e,
                      const juce::MouseWheelDetails &w) override;
  juce::RangedAudioParameter *typeInParameter() const override {
    return link.parameterOrNull();
  }

private:
  juce::String readoutText() const override;
  void valueArrived();

  // Declared before link: the link reports its first value while it is built.
  analog::topbar::ControlMotion motion{*this, 0.0};
  bool wheeling = false;
  ParamLink link;
  std::unique_ptr<analog::topbar::KnobGesture> gesture;
  bool ignoreDrag = false;
};

// Stepped knob (several detents): one angle per choice index, never an
// in-between value. Every step change is drawn as a short rotation.
class SelectorKnob : public PullteqControl {
public:
  SelectorKnob(const PullteqArt &art, juce::Point<int> centre,
               juce::RangedAudioParameter *parameter,
               PullteqArt::Part part,
               std::vector<float> anglesDegrees, bool mirrored);

  void paint(juce::Graphics &g) override;
  void mouseDown(const juce::MouseEvent &e) override;
  void mouseDrag(const juce::MouseEvent &e) override;
  void mouseUp(const juce::MouseEvent &e) override;
  void mouseWheelMove(const juce::MouseEvent &e,
                      const juce::MouseWheelDetails &w) override;
  juce::RangedAudioParameter *typeInParameter() const override {
    return link.parameterOrNull();
  }

private:
  int index() const;
  float angleAt(double position) const;
  void moveTo(int newIndex, bool inGesture);
  juce::String readoutText() const override;

  // Declared before link: the link reports its first value while it is built.
  PullteqArt::Part part;
  std::vector<float> angles;
  bool mirrored;
  analog::topbar::ControlMotion motion{*this, 0.0};
  ParamLink link;
  int dragStartIndex = 0;
  float dragStartY = 0.0f;
  bool ignoreDrag = false;
};

// Boolean state shared by one or two views (Power knob and Power LED share
// one).
class ToggleState {
public:
  ToggleState(juce::RangedAudioParameter *parameter, bool fallbackDefault);

  bool get() const { return link.value() >= 0.5f; }
  void toggle() { link.setAsCompleteGesture(get() ? 0.0f : 1.0f); }
  juce::RangedAudioParameter *parameterOrNull() const { return link.parameterOrNull(); }
  void beginGesture() { link.beginGesture(); }
  void set(bool value) { link.setDuringGesture(value ? 1.0f : 0.0f); }
  void endGesture() { link.endGesture(); }
  void addListener(std::function<void()> listener) {
    listeners.push_back(std::move(listener));
  }

private:
  std::vector<std::function<void()>> listeners;
  ParamLink link;
};

// Switch: two states. Click toggles. Draggable variants jump to the state on
// the side the vertical drag reaches, all inside one host gesture. The Drag
// value names the parameter value the UP side sets.
class ToggleControl : public PullteqControl {
public:
  // towardTrue is the drawn state: exactly 0 or 1 at rest, in between only
  // while a Rotate or Fade motion plays.
  using PaintState = std::function<void(const ToggleControl &,
                                        juce::Graphics &, float towardTrue)>;
  using TextForState = std::function<juce::String(bool)>;

  enum class Drag { None, UpSetsTrue, UpSetsFalse };
  // None jumps; Rotate turns like a one-step selector; Fade cross-fades.
  enum class Motion { None, Rotate, Fade };

  ToggleControl(const PullteqArt &art, juce::Point<int> centre, float hitRadius,
                ToggleState &state, PaintState paintState,
                TextForState textForState, Drag drag = Drag::None,
                Motion motionMode = Motion::None);

  void paint(juce::Graphics &g) override;
  void mouseDown(const juce::MouseEvent &) override;
  void mouseDrag(const juce::MouseEvent &e) override;
  void mouseUp(const juce::MouseEvent &e) override;
  juce::RangedAudioParameter *hostParameter() const { return state.parameterOrNull(); }

private:
  juce::String readoutText() const override {
    return textForState(state.get());
  }
  bool upValue() const { return drag == Drag::UpSetsTrue; }
  float stateUpPosition() const { return state.get() == upValue() ? 1.0f : 0.0f; }

  ToggleState &state;
  PaintState paintState;
  TextForState textForState;
  Drag drag;
  Motion motionKind;
  analog::topbar::ControlMotion motion;
  bool dragged = false;
  bool rightClickIgnored = false;
  float dragStartUp = 0.0f;
};
