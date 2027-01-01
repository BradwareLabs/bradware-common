#pragma once

#include <functional>
#include <initializer_list>

#include <juce_gui_basics/juce_gui_basics.h>

namespace bradware::ui {

struct SevenSegmentStyle {
  juce::Colour activeColour{0xffff281c};
  juce::Colour inactiveColour{0xff3c0d10};
  float strokeWidth = 2.3f;
  float slantRatio = 0.11f;
  bool showDecimalPoint = false;
};

void drawLED(juce::Graphics &g, float cx, float cy, float level, float scale = 1.f);
void drawLED(juce::Graphics &g, float cx, float cy, bool isLit, float scale = 1.f);

// Map ASCII digit/letter to segments a..g
int sevenSegmentMask(juce::juce_wchar ch);

void drawSevenSegmentDigit(juce::Graphics &g, juce::Rectangle<float> bounds, juce::juce_wchar ch,
                           const SevenSegmentStyle &style = {});

void drawRadialTick(juce::Graphics &g, float cx, float cy, float degrees, float innerRadius, float outerRadius,
                    juce::Colour colour, float thickness = 1.15f);

void drawBezelFrame(juce::Graphics &g, juce::Rectangle<float> outer, float thickness, juce::Colour top,
                    juce::Colour side, juce::Colour bottom);

void drawPolylineGlyph(juce::Graphics &g, float cx, float cy, std::initializer_list<juce::Point<float>> points,
                       juce::Colour colour, float thickness = 1.f);

void drawSineGlyph(juce::Graphics &g, float cx, float cy, juce::Colour colour, float halfWidth = 6.f,
                   float peakHeight = 7.f, float thickness = 1.f);

void drawLockBadge(juce::Graphics &g, float cx, float cy, juce::Colour colour = juce::Colour(0xff4fc3f7));

// Cache static panel artwork at physical DPI
class HighDPIBackdropCache {
public:
  void invalidate() {
    image = {};
    cachedScale = 0;
  }

  void draw(juce::Graphics &g, int logicalWidth, int logicalHeight,
            const std::function<void(juce::Graphics &)> &renderStatic);

private:
  juce::Image image;
  int cachedScale = 0;
};

} // namespace bradware::ui
