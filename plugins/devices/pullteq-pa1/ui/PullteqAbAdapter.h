#pragma once

#include "abcompare/AbCompare.h"
#include "ui/topbar/AbSwitch.h"

// Lets the shared top bar drive the Pullteq processor's A/B backend.
class PullteqAbAdapter : public analog::topbar::AbSwitch {
public:
  explicit PullteqAbAdapter(analog::abcompare::AbCompare &backend)
      : backend(backend) {}

  int activeSlot() const override { return backend.activeSlot(); }
  void select(int slot) override { backend.select(slot); }
  void copyAToB() override { backend.copyAToB(); }
  void addListener(juce::ChangeListener *listener) override {
    backend.addChangeListener(listener);
  }
  void removeListener(juce::ChangeListener *listener) override {
    backend.removeChangeListener(listener);
  }

private:
  analog::abcompare::AbCompare &backend;
};
