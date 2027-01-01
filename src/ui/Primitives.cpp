#include "bradware/ui/Primitives.h"

#include <cmath>

namespace bradware::ui {

void drawLED(juce::Graphics &g, float cx, float cy, float level, float scale) {
  level = juce::jlimit(0.f, 1.f, level);

  const float bezelRadius = 3.9f * scale;
  const float haloRadius = 9.5f * scale;
  const float diodeRadius = 2.9f * scale;
  const float coreRadius = 1.2f * scale;

  g.setColour(juce::Colour(0xff0b0c0e));
  g.fillEllipse(cx - bezelRadius, cy - bezelRadius, bezelRadius * 2.f, bezelRadius * 2.f);
  g.setColour(juce::Colour(0xff38393e));
  g.drawEllipse(cx - bezelRadius, cy - bezelRadius, bezelRadius * 2.f, bezelRadius * 2.f, 0.8f * scale);

  if (level > 0.01f) {
    juce::ColourGradient halo(juce::Colour(0xffff2b1a).withAlpha(0.55f * level), cx, cy, juce::Colour(0x00ff2b1a),
                              cx + haloRadius, cy, true);
    g.setGradientFill(halo);
    g.fillEllipse(cx - haloRadius, cy - haloRadius, haloRadius * 2.f, haloRadius * 2.f);
  }

  g.setColour(juce::Colour(0xff3a0d0d).interpolatedWith(juce::Colour(0xffff2414), level));
  g.fillEllipse(cx - diodeRadius, cy - diodeRadius, diodeRadius * 2.f, diodeRadius * 2.f);

  if (level > 0.05f) {
    g.setColour(juce::Colour(0xffffd8a8).withAlpha(0.85f * level));
    g.fillEllipse(cx - coreRadius, cy - 1.4f * scale, coreRadius * 2.f, coreRadius * 2.f);
  }
}

void drawLED(juce::Graphics &g, float cx, float cy, bool isLit, float scale) {
  drawLED(g, cx, cy, isLit ? 1.f : 0.f, scale);
}

int sevenSegmentMask(juce::juce_wchar ch) {
  switch (ch) {
  case '0':
    return 0x3f;
  case '1':
    return 0x06;
  case '2':
    return 0x5b;
  case '3':
    return 0x4f;
  case '4':
    return 0x66;
  case '5':
    return 0x6d;
  case '6':
    return 0x7d;
  case '7':
    return 0x07;
  case '8':
    return 0x7f;
  case '9':
    return 0x6f;
  case '-':
    return 0x40;
  case 'A':
    return 0x77;
  case 'b':
    return 0x7c;
  case 'C':
    return 0x39;
  case 'd':
    return 0x5e;
  case 'E':
    return 0x79;
  case 'e':
    return 0x7b;
  case 'F':
    return 0x71;
  case 'G':
    return 0x3d;
  case 'k':
    return 0x75;
  case 'n':
    return 0x54;
  case 'o':
    return 0x5c;
  case 'P':
    return 0x73;
  case 'r':
    return 0x50;
  case 't':
    return 0x78;
  case 'y':
    return 0x6e;
  default:
    return 0;
  }
}

void drawSevenSegmentDigit(juce::Graphics &g, juce::Rectangle<float> bounds, juce::juce_wchar ch,
                           const SevenSegmentStyle &style) {
  const int mask = sevenSegmentMask(ch);
  const float x = bounds.getX();
  const float y = bounds.getY();
  const float w = bounds.getWidth();
  const float h = bounds.getHeight();
  const float halfH = 0.5f * h;
  const float slant = h * style.slantRatio;
  const float halfSlant = 0.5f * slant;
  const float gap = juce::jmax(1.f, 0.55f * style.strokeWidth);

  // Slanted segment endpoints for a..g
  const juce::Line<float> segments[7] = {
      {x + slant + gap, y, x + w - gap, y},
      {x + w, y + gap, x + w - halfSlant, y + halfH - gap},
      {x + w - halfSlant, y + halfH + gap, x + w - slant, y + h - gap},
      {x + gap, y + h, x + w - slant - gap, y + h},
      {x + halfSlant, y + halfH + gap, x, y + h - gap},
      {x + slant, y + gap, x + halfSlant, y + halfH - gap},
      {x + halfSlant + gap, y + halfH, x + w - halfSlant - gap, y + halfH},
  };

  for (int i = 0; i < 7; ++i) {
    g.setColour(((mask >> i) & 1) != 0 ? style.activeColour : style.inactiveColour);
    g.drawLine(segments[i], style.strokeWidth);
  }

  if (style.showDecimalPoint) {
    const float dotDiameter = style.strokeWidth * 1.25f;
    g.setColour(style.activeColour);
    g.fillEllipse(x + w - slant + dotDiameter * 0.5f, y + h - dotDiameter * 0.5f, dotDiameter, dotDiameter);
  }
}

void drawRadialTick(juce::Graphics &g, float cx, float cy, float degrees, float innerRadius, float outerRadius,
                    juce::Colour colour, float thickness) {
  const float radians = juce::degreesToRadians(degrees);
  const float sineAngle = std::sin(radians);
  const float cosineAngle = -std::cos(radians);

  g.setColour(colour);
  g.drawLine(cx + innerRadius * sineAngle, cy + innerRadius * cosineAngle, cx + outerRadius * sineAngle,
             cy + outerRadius * cosineAngle, thickness);
}

void drawBezelFrame(juce::Graphics &g, juce::Rectangle<float> outer, float thickness, juce::Colour top,
                    juce::Colour side, juce::Colour bottom) {
  const auto inner = outer.reduced(thickness);
  auto drawFace = [&g](juce::Point<float> topLeft, juce::Point<float> topRight, juce::Point<float> bottomRight,
                       juce::Point<float> bottomLeft, juce::Colour colour) {
    juce::Path quad;
    quad.addQuadrilateral(topLeft.x, topLeft.y, topRight.x, topRight.y, bottomRight.x, bottomRight.y, bottomLeft.x,
                          bottomLeft.y);
    g.setColour(colour);
    g.fillPath(quad);
  };

  drawFace(outer.getTopLeft(), outer.getTopRight(), inner.getTopRight(), inner.getTopLeft(), top);
  drawFace(outer.getTopRight(), outer.getBottomRight(), inner.getBottomRight(), inner.getTopRight(), side);
  drawFace(outer.getBottomRight(), outer.getBottomLeft(), inner.getBottomLeft(), inner.getBottomRight(), bottom);
  drawFace(outer.getBottomLeft(), outer.getTopLeft(), inner.getTopLeft(), inner.getBottomLeft(), side.brighter(0.15f));

  g.setColour(juce::Colour(0xd0000000));
  for (const auto &corner :
       {std::pair(outer.getTopLeft(), inner.getTopLeft()), std::pair(outer.getTopRight(), inner.getTopRight()),
        std::pair(outer.getBottomLeft(), inner.getBottomLeft()),
        std::pair(outer.getBottomRight(), inner.getBottomRight())})
    g.drawLine(juce::Line<float>(corner.first, corner.second), 0.9f);
}

void drawPolylineGlyph(juce::Graphics &g, float cx, float cy, std::initializer_list<juce::Point<float>> points,
                       juce::Colour colour, float thickness) {
  juce::Path path;
  bool isFirst = true;
  for (const auto &point : points) {
    if (isFirst)
      path.startNewSubPath(cx + point.x, cy + point.y);

    else
      path.lineTo(cx + point.x, cy + point.y);

    isFirst = false;
  }

  g.setColour(colour);
  g.strokePath(path, juce::PathStrokeType(thickness));
}

void drawSineGlyph(juce::Graphics &g, float cx, float cy, juce::Colour colour, float halfWidth, float peakHeight,
                   float thickness) {
  juce::Path path;
  path.startNewSubPath(cx - halfWidth, cy);
  path.quadraticTo(cx - 0.5f * halfWidth, cy - peakHeight, cx, cy);
  path.quadraticTo(cx + 0.5f * halfWidth, cy + peakHeight, cx + halfWidth, cy);

  g.setColour(colour);
  g.strokePath(path, juce::PathStrokeType(thickness));
}

void HighDPIBackdropCache::draw(juce::Graphics &g, int logicalWidth, int logicalHeight,
                                const std::function<void(juce::Graphics &)> &renderStatic) {
  const int scale = juce::jlimit(1, 3, int(std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() - 0.05f)));
  if (image.isNull() || cachedScale != scale || image.getWidth() != logicalWidth * scale ||
      image.getHeight() != logicalHeight * scale) {
    cachedScale = scale;
    image = juce::Image(juce::Image::RGB, logicalWidth * scale, logicalHeight * scale, true);
    juce::Graphics bg(image);
    bg.addTransform(juce::AffineTransform::scale(float(scale)));
    renderStatic(bg);
  }

  g.drawImage(image, 0, 0, logicalWidth, logicalHeight, 0, 0, image.getWidth(), image.getHeight());
}

void drawLockBadge(juce::Graphics &g, float cx, float cy, juce::Colour colour) {
  g.setColour(juce::Colour(0xd8101216));
  g.fillRoundedRectangle(cx - 5.5f, cy - 5.5f, 11.f, 11.f, 2.5f);

  g.setColour(colour);
  juce::Path shackle;
  shackle.addCentredArc(cx, cy - 1.3f, 2.2f, 2.4f, 0.f, -juce::MathConstants<float>::halfPi,
                        juce::MathConstants<float>::halfPi, true);
  g.strokePath(shackle, juce::PathStrokeType(1.3f));
  g.fillRoundedRectangle(cx - 3.3f, cy - 0.8f, 6.6f, 4.8f, 1.f);

  g.setColour(juce::Colour(0xff050506));
  g.fillEllipse(cx - 0.8f, cy + 0.8f, 1.6f, 1.6f);
}

} // namespace bradware::ui
