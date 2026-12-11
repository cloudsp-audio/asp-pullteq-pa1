#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <map>
#include <memory>

// Vector artwork shared by all editor instances in a process (held through
// juce::SharedResourcePointer). Moving parts stay vectors and are drawn
// rotated on every paint. The static backplate is rasterised at the exact
// device-pixel size and cached per size with reference counting; the last
// released plate is kept for the next editor. Message thread only.
class PullteqArt {
public:
  static constexpr int canvasLogicalPx = 80;
  static constexpr int backplateWidth = 1000;
  static constexpr int backplateHeight = 276;

  enum class Part {
    knobPrimary,
    knobParam,
    knobAttenuationSelect,
    knobPower,
    ledOn,
    ledOff,
    switchLever
  };

  PullteqArt();

  // Draws a part into the 80x80 logical canvas, turned about its centre (0 is
  // up, positive is clockwise).
  void drawPart(juce::Graphics &g, Part part, float degrees,
                bool mirrored = false, float opacity = 1.0f) const;

  struct Plate {
    juce::Image image;
    juce::Colour edgeColour;
  };

  // Each acquire must be paired with one release for the same width.
  Plate acquirePlate(int pixelWidth, int pixelHeight);
  void releasePlate(int pixelWidth);

  size_t cachedPlateBytes() const;
  size_t cachedPlateCount() const { return plates.size(); }

private:
  struct CacheEntry {
    Plate plate;
    int references = 0;
  };

  std::unique_ptr<juce::Drawable> backplate;
  std::unique_ptr<juce::Drawable> parts[7];
  std::map<int, CacheEntry> plates;
};

// One editor's claim on the cached plate for its current device scale.
class PlateHolder {
public:
  explicit PlateHolder(PullteqArt &artToUse) : art(artToUse) {}
  ~PlateHolder();
  PlateHolder(const PlateHolder &) = delete;
  PlateHolder &operator=(const PlateHolder &) = delete;

  // Switches to the plate for this device scale; does nothing when the pixel
  // size is unchanged.
  void useScale(double physicalScale);
  const PullteqArt::Plate &plate() const { return current; }
  int pixelWidth() const { return width; }

private:
  PullteqArt &art;
  PullteqArt::Plate current;
  int width = 0;
};
