#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>

// One UI-side view of a host parameter. If the parameter does not exist (for
// example x_bypass before the shell adds it) it falls back to a local value so
// the editor still works.
class ParamLink {
public:
  ParamLink(juce::RangedAudioParameter *parameterToUse, float fallbackDefault,
            std::function<void()> changed);
  ParamLink(const ParamLink &) = delete;
  ParamLink &operator=(const ParamLink &) = delete;

  juce::RangedAudioParameter *parameterOrNull() const { return parameter; }
  float value() const { return current; }
  float defaultValue() const;
  float minimum() const;
  float maximum() const;
  juce::String textFor(float denormalisedValue) const;

  void beginGesture();
  void setDuringGesture(float denormalisedValue);
  void endGesture();
  void setAsCompleteGesture(float denormalisedValue);

private:
  void settle();

  juce::RangedAudioParameter *parameter;
  float fallbackDefault;
  std::function<void()> onChanged;
  float current;
  std::unique_ptr<juce::ParameterAttachment> attachment;
};
