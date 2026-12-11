#pragma once

#include "EarlyLoadingCover.h"
#include "LoadingPlaceholder.h"
#include "PullteqAbAdapter.h"
#include "PullteqFaceplate.h"
#include "ui/topbar/OversamplingDiagnostics.h"
#include "ui/topbar/TopBar.h"
#include "ui/hostmenu/HostParameterMenu.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>
#include <memory>
#include <vector>

// Acquired by the editor's deferred build, after the placeholder's first paint.
// A holder passed in by the plugin keeps it until the instance is destroyed, so
// a reopened editor reuses the parsed artwork, the cached plate and the fonts.
// Never a static: images must die before JUCE shuts down.
struct PullteqEditorResources {
  juce::SharedResourcePointer<PullteqArt> art;
  juce::SharedResourcePointer<analog::topbar::TopBarFonts> fonts;
};

class PullteqEditor : public juce::AudioProcessorEditor,
                     private juce::Timer {
public:
  // diagnostics may be empty; the menu then shows defaults. presets may be
  // null; the preset bar is then left out. abCompare may be null; the bar then
  // shows A selected and B does nothing.
  PullteqEditor(juce::AudioProcessor &processor,
               juce::AudioProcessorValueTreeState &state,
               OversamplingDiagnosticsProvider diagnostics = {},
               analog::presets::PresetManager *presets = nullptr,
               analog::abcompare::AbCompare *abCompare = nullptr,
               std::unique_ptr<PullteqEditorResources> *resourceHolder = nullptr);

  ~PullteqEditor() override;

  // UI scale in percent (50..200); stored on the APVTS state tree.
  void setUiScalePercent(int percent);
  int getUiScalePercent() const { return uiScalePercent; }

  // On = the platform's default renderer, off = the software renderer.
  void setGpuAcceleration(bool enabled);
  bool getGpuAcceleration() const { return gpuAcceleration; }

  // Off = every control change is drawn at once (no glides, rotations or
  // fades), exactly as without the motion code.
  void setAnimations(bool on);

  // Assigned by the plugin; the hamburger item does nothing while empty.
  std::function<void()> onSaveStartupDefaults;

  // Builds the real UI now if it is not built yet, then the backplate for a
  // device scale (message thread).
  void prepareForScale(double physicalScale);

private:
  // Holds everything and is scaled as one; the editor itself only sets the size.
  struct Content : juce::Component {
    std::function<void(juce::Graphics &)> onPaint;
    void paint(juce::Graphics &g) override;
  };

  analog::topbar::TopBarConfig makeBarConfig();
  void paintContent(juce::Graphics &g);
  void buildContent();
  void resized() override;
  void paintOverChildren(juce::Graphics &g) override;
  void applyUiScale();
  void applyRenderingEngine();
  bool renderingEngineChoiceAvailable() const;
  bool storedAnimations() const;
  void applyAnimations(bool on);
  // One low-rate timer polls everything that cannot notify (diagnostics, the
  // state tree swapped by replaceState(), preset name, processing mode); it
  // runs only while the editor is showing.
  void visibilityChanged() override;
  void parentHierarchyChanged() override;
  bool wantsLayerBackedView() const override;
  void askHostToFitEditor();
  void updateTimer();
  void timerCallback() override;
  static const juce::AudioProcessorParameter *hostParameterOf(juce::Component &component);

  juce::AudioProcessorValueTreeState &apvts;
  OversamplingDiagnosticsProvider diagnostics;
  analog::presets::PresetManager *presets;
  int uiScalePercent;
  bool gpuAcceleration;
  bool animations = true;
  juce::ComponentPeer *enginePeer = nullptr;
  int defaultEngineIndex = -1;
  std::unique_ptr<PullteqEditorResources> ownedResources;
  std::unique_ptr<PullteqEditorResources> *resources;
  Content content;
  std::unique_ptr<EarlyLoadingCover> earlyCover;
  std::unique_ptr<LoadingPlaceholder> placeholder;
  std::unique_ptr<PullteqFaceplate> faceplate;
  std::unique_ptr<PullteqAbAdapter> abAdapter;
  std::unique_ptr<analog::topbar::TopBar> topBar;
  analog::hostmenu::HostParameterMenu hostMenu{*this, apvts, "x_bypass", hostParameterOf};
};
