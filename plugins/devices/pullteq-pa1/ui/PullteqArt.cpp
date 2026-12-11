#include "PullteqArt.h"

#include "PullteqArtData.h"

#include <cmath>

namespace {

constexpr float partCanvas = 320.0f;
constexpr float plateCanvasWidth = 2000.0f;
constexpr float plateCanvasHeight = 552.0f;
constexpr double scaleEpsilon = 1.0e-4;

// The embedded number-wheel rasters are the only bitmaps in the artwork; give
// them the best filter (area-average down, bicubic up).
void useBestImageFiltering(juce::Drawable &drawable) {
  if (auto *image = dynamic_cast<juce::DrawableImage *>(&drawable))
    image->setImageResamplingQuality(juce::Graphics::highResamplingQuality);
  if (auto *composite = dynamic_cast<juce::DrawableComposite *>(&drawable))
    for (int i = 0; i < composite->getNumChildren(); ++i)
      useBestImageFiltering(composite->getChild(i));
}

std::unique_ptr<juce::Drawable> parse(const char *data, int size) {
  return juce::Drawable::createFromImageData(data, static_cast<size_t>(size));
}

} // namespace

PullteqArt::PullteqArt() {
  using namespace PullteqArtData;
  backplate = parse(backplate_svg, backplate_svgSize);
  if (backplate != nullptr)
    useBestImageFiltering(*backplate);
  const struct {
    Part part;
    const char *data;
    int size;
  } sources[] = {
      {Part::knobPrimary, knob_primary_svg, knob_primary_svgSize},
      {Part::knobParam, knob_param_svg, knob_param_svgSize},
      {Part::knobAttenuationSelect, knob_attenuation_select_svg,
       knob_attenuation_select_svgSize},
      {Part::knobPower, knob_power_svg, knob_power_svgSize},
      {Part::ledOn, led_on_svg, led_on_svgSize},
      {Part::ledOff, led_off_svg, led_off_svgSize},
      {Part::switchLever, switch_svg, switch_svgSize},
  };
  for (const auto &source : sources)
    parts[static_cast<size_t>(source.part)] = parse(source.data, source.size);
}

void PullteqArt::drawPart(juce::Graphics &g, Part part, float degrees,
                         bool mirrored, float opacity) const {
  const auto &drawable = parts[static_cast<size_t>(part)];
  if (drawable == nullptr)
    return;
  const float fit = static_cast<float>(canvasLogicalPx) / partCanvas;
  const auto transform =
      juce::AffineTransform::translation(-partCanvas / 2, -partCanvas / 2)
          .scaled(mirrored ? -fit : fit, fit)
          .rotated(juce::degreesToRadians(degrees))
          .translated(canvasLogicalPx / 2.0f, canvasLogicalPx / 2.0f);
  drawable->draw(g, opacity, transform);
}

PullteqArt::Plate PullteqArt::acquirePlate(int pixelWidth, int pixelHeight) {
  auto found = plates.find(pixelWidth);
  if (found == plates.end()) {
    Plate plate;
    // The platform's native image type: Direct2D cannot draw a plain software
    // image reliably.
    plate.image =
        juce::Image(juce::Image::ARGB, pixelWidth, pixelHeight, true);
    if (backplate != nullptr) {
      juce::Graphics g(plate.image);
      g.addTransform(juce::AffineTransform::scale(
          static_cast<float>(pixelWidth) / plateCanvasWidth,
          static_cast<float>(pixelHeight) / plateCanvasHeight));
      backplate->draw(g, 1.0f);
    }
    // The SVG's background rect starts at x=0.29, leaving a seam on the left
    // edge; the editor underlays the plate's own colour.
    plate.edgeColour = plate.image.getPixelAt(pixelWidth / 2, 2);
    found = plates.emplace(pixelWidth, CacheEntry{plate, 0}).first;
  }
  ++found->second.references;
  return found->second.plate;
}

void PullteqArt::releasePlate(int pixelWidth) {
  const auto found = plates.find(pixelWidth);
  if (found == plates.end())
    return;
  if (--found->second.references > 0)
    return;
  // The last released plate stays cached for the next editor; older unused
  // plates are dropped.
  for (auto entry = plates.begin(); entry != plates.end();)
    entry = entry != found && entry->second.references <= 0 ? plates.erase(entry)
                                                            : std::next(entry);
}

size_t PullteqArt::cachedPlateBytes() const {
  size_t bytes = 0;
  for (const auto &[width, entry] : plates)
    bytes += static_cast<size_t>(entry.plate.image.getWidth()) *
             static_cast<size_t>(entry.plate.image.getHeight()) * 4u;
  return bytes;
}

PlateHolder::~PlateHolder() {
  if (width > 0)
    art.releasePlate(width);
}

void PlateHolder::useScale(double physicalScale) {
  // Rounded up so the plate always covers the component; the overshoot is
  // clipped.
  const int wantedWidth = static_cast<int>(std::ceil(
      PullteqArt::backplateWidth * physicalScale - scaleEpsilon));
  const int wantedHeight = static_cast<int>(std::ceil(
      PullteqArt::backplateHeight * physicalScale - scaleEpsilon));
  if (wantedWidth == width || wantedWidth <= 0)
    return;
  auto next = art.acquirePlate(wantedWidth, wantedHeight);
  if (width > 0)
    art.releasePlate(width);
  current = std::move(next);
  width = wantedWidth;
}
