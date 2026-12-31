#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace bradware::ui {

struct LabelStyle {
  float height = 8.f;
  float scaleX = 1.f;
  float maxWidth = 0.f;
  juce::Colour colour = juce::Colours::white;
  juce::Justification justification = juce::Justification::centred;
  float baselineOffsetRatio = 0.f; // > 0 aligns baseline, = 0 centers path optically
};

juce::Font panelFont(float height);

float measureVectorTextWidth(const juce::String &text, float height, float scaleX = 1.f);

void drawVectorLabel(juce::Graphics &g, const juce::String &text, float anchorX, float centerY,
                     const LabelStyle &style = {});

// Draw centered label flanked by rules
void drawRuledLabel(juce::Graphics &g, const juce::String &text, float leftX, float rightX, float centerY,
                    const LabelStyle &style = {}, float ruleThickness = 1.7f, float gapPadding = 3.f);

} // namespace bradware::ui
