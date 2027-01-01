#include <bradware/ui/MIDILearnOverlay.h>
#include <bradware/ui/Typography.h>

namespace bradware::ui {

MIDILearnOverlay::MIDILearnOverlay(plugin::MIDILearnMap &midiLearnMap, MIDILearnOverlayStyle overlayStyle)
    : midiLearn(midiLearnMap), style(overlayStyle) {}

void MIDILearnOverlay::paint(juce::Graphics &g) {
  g.setColour(style.dimColour);
  g.fillRect(0, style.dimTopY, getWidth(), juce::jmax(0, getHeight() - style.dimTopY));

  const bool flash = (juce::Time::getMillisecondCounter() / 300u) % 2u == 0u;
  const int currentArmed = midiLearn.armedTarget();

  for (const auto &region : regions) {
    const bool armed = currentArmed == region.target;
    const int controllerSlot = midiLearn.controllerForTarget(region.target);
    const auto rect = region.bounds.toFloat();

    if (controllerSlot >= 0 || armed) {
      g.setColour(armed ? style.armedColour.withAlpha(flash ? 0.8f : 0.35f) : style.mappedFillColour);
      g.fillRect(rect);
    }

    g.setColour(armed ? juce::Colours::white : style.outlineColour);
    g.drawRect(rect, 1.f);

    if (controllerSlot >= 0) {
      g.setColour(style.badgeBackgroundColour);
      g.fillRect(rect.getCentreX() - 10.f, rect.getY(), 20.f, 9.f);

      LabelStyle badgeStyle;
      badgeStyle.height = 8.f;
      badgeStyle.scaleX = 0.92f;
      badgeStyle.maxWidth = 19.f;
      badgeStyle.colour = style.textColour;
      badgeStyle.baselineOffsetRatio = 0.326f;
      drawVectorLabel(g, "CC" + juce::String(controllerSlot % 128), rect.getCentreX(), rect.getY() + 4.5f, badgeStyle);
    }
  }

  if (!style.bannerBounds.isEmpty()) {
    g.setColour(style.badgeBackgroundColour);
    g.fillRoundedRectangle(style.bannerBounds.toFloat(), 4.f);

    const bool waiting = currentArmed >= 0;
    LabelStyle bannerStyle;
    bannerStyle.height = 12.f;
    bannerStyle.scaleX = 0.92f;
    bannerStyle.maxWidth = float(style.bannerBounds.getWidth() - 12);
    bannerStyle.colour = waiting ? style.armedColour.brighter(0.4f) : style.textColour;
    bannerStyle.baselineOffsetRatio = 0.326f;
    drawVectorLabel(g,
                    waiting ? "Now move a knob, slider or button on your controller"
                            : "MIDI LEARN: click a control to assign, right-click to clear",
                    float(style.bannerBounds.getCentreX()), float(style.bannerBounds.getCentreY()), bannerStyle);
  }
}

void MIDILearnOverlay::mouseDown(const juce::MouseEvent &e) {
  for (const auto &region : regions) {
    if (region.bounds.contains(e.getPosition())) {
      if (e.mods.isPopupMenu()) {
        midiLearn.clearTarget(region.target);
        midiLearn.cancelLearn();

      } else
        midiLearn.armTarget(midiLearn.armedTarget() == region.target ? -1 : region.target);

      repaint();
      return;
    }
  }
}

} // namespace bradware::ui
