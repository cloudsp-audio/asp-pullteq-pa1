#include "ParamLink.h"

ParamLink::ParamLink(juce::RangedAudioParameter *parameterToUse, float fallback,
                     std::function<void()> changed)
    : parameter(parameterToUse), fallbackDefault(fallback),
      onChanged(std::move(changed)), current(fallback) {
  if (parameter == nullptr)
    return;
  attachment = std::make_unique<juce::ParameterAttachment>(*parameter,
                                                           [this](float value) {
                                                             current = value;
                                                             onChanged();
                                                           });
  attachment->sendInitialUpdate();
}

float ParamLink::defaultValue() const {
  return parameter != nullptr
             ? parameter->convertFrom0to1(parameter->getDefaultValue())
             : fallbackDefault;
}

float ParamLink::minimum() const {
  return parameter != nullptr ? parameter->getNormalisableRange().start : 0.0f;
}

float ParamLink::maximum() const {
  return parameter != nullptr ? parameter->getNormalisableRange().end : 1.0f;
}

juce::String ParamLink::textFor(float value) const {
  return parameter != nullptr
             ? parameter->getText(parameter->convertTo0to1(value), 0)
             : juce::String(value, 1);
}

void ParamLink::beginGesture() {
  if (attachment != nullptr)
    attachment->beginGesture();
}

void ParamLink::endGesture() {
  if (attachment != nullptr)
    attachment->endGesture();
}

void ParamLink::setDuringGesture(float value) {
  if (attachment != nullptr)
    attachment->setValueAsPartOfGesture(value);
  else
    current = value;
  settle();
}

void ParamLink::setAsCompleteGesture(float value) {
  if (attachment != nullptr)
    attachment->setValueAsCompleteGesture(value);
  else
    current = value;
  settle();
}

// The attachment ignores callbacks caused by its own writes, so read back the
// value the parameter actually took (it may have been snapped to a step).
void ParamLink::settle() {
  if (parameter != nullptr)
    current = parameter->convertFrom0to1(parameter->getValue());
  onChanged();
}
