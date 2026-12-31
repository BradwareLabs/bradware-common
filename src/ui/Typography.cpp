#include "bradware/ui/Typography.h"
#include "BradwareAssets.h"

namespace bradware::ui {

juce::Font panelFont(float height) {
  static const auto typeface = juce::Typeface::createSystemTypefaceFor(
      BradwareAssets::LiberationSansBold_ttf, static_cast<size_t>(BradwareAssets::LiberationSansBold_ttfSize));

  return juce::Font(juce::FontOptions(typeface).withHeight(height));
}

float measureVectorTextWidth(const juce::String &text, float height, float scaleX) {
  juce::GlyphArrangement glyphs;
  glyphs.addLineOfText(panelFont(height), text, 0.f, 0.f);

  juce::Path path;
  glyphs.createPath(path);

  return path.getBounds().getWidth() * scaleX;
}

void drawVectorLabel(juce::Graphics &g, const juce::String &text, float anchorX, float centerY,
                     const LabelStyle &style) {
  juce::GlyphArrangement glyphs;
  glyphs.addLineOfText(panelFont(style.height), text, 0.f, 0.f);

  juce::Path path;
  glyphs.createPath(path);
  const auto bounds = path.getBounds();
  if (bounds.isEmpty())
    return;

  float effectiveScaleX = style.scaleX;
  if (style.maxWidth > 0.f)
    effectiveScaleX = juce::jmin(effectiveScaleX, style.maxWidth / bounds.getWidth());

  float originX = bounds.getCentreX();
  if (style.justification.testFlags(juce::Justification::left))
    originX = bounds.getX();
  else if (style.justification.testFlags(juce::Justification::right))
    originX = bounds.getRight();

  const float targetY = style.baselineOffsetRatio > 0.f ? (centerY + style.height * style.baselineOffsetRatio)
                                                        : (centerY - bounds.getCentreY());

  path.applyTransform(
      juce::AffineTransform::translation(-originX, 0.f).scaled(effectiveScaleX, 1.f).translated(anchorX, targetY));
  g.setColour(style.colour);
  g.fillPath(path);
}

void drawRuledLabel(juce::Graphics &g, const juce::String &text, float leftX, float rightX, float centerY,
                    const LabelStyle &style, float ruleThickness, float gapPadding) {
  const float centerX = 0.5f * (leftX + rightX);
  const float halfGap = 0.5f * measureVectorTextWidth(text, style.height, style.scaleX) + gapPadding;
  const float leftRuleEnd = centerX - halfGap;
  const float rightRuleStart = centerX + halfGap;

  g.setColour(style.colour);

  if (leftRuleEnd > leftX)
    g.fillRect(leftX, centerY - 0.5f * ruleThickness, leftRuleEnd - leftX, ruleThickness);

  if (rightX > rightRuleStart)
    g.fillRect(rightRuleStart, centerY - 0.5f * ruleThickness, rightX - rightRuleStart, ruleThickness);

  drawVectorLabel(g, text, centerX, centerY, style);
}

} // namespace bradware::ui
