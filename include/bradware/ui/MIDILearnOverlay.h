#pragma once

#include <vector>

#include <bradware/plugin/MIDILearn.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace bradware::ui {

struct MIDILearnOverlayStyle {
  int dimTopY = 0;
  juce::Rectangle<int> bannerBounds{566, 54, 424, 23};
  juce::Rectangle<int> passthroughBounds{};
  juce::Colour dimColour{0x70000000};
  juce::Colour armedColour{0xffd55a1d};
  juce::Colour mappedFillColour{0x8830a060};
  juce::Colour outlineColour{0xff6fc3ff};
  juce::Colour badgeBackgroundColour{0xff050506};
  juce::Colour textColour{0xffd1d8ef};
};

// Click any highlighted control to arm MIDI CC learn; right-click to clear
class MIDILearnOverlay : public juce::Component {
public:
  explicit MIDILearnOverlay(plugin::MIDILearnMap &MIDILearnMap, MIDILearnOverlayStyle overlayStyle = {});

  void setStyle(MIDILearnOverlayStyle overlayStyle) {
    style = overlayStyle;
    repaint();
  }

  void addRegion(juce::Rectangle<int> bounds, int target) { regions.push_back({bounds, target}); }
  void clearRegions() { regions.clear(); }

  void paint(juce::Graphics &g) override;
  void mouseDown(const juce::MouseEvent &e) override;
  bool hitTest(int x, int y) override { return !style.passthroughBounds.contains(x, y); }

private:
  struct TargetRegion {
    juce::Rectangle<int> bounds;
    int target = -1;
  };

  plugin::MIDILearnMap &midiLearn;
  MIDILearnOverlayStyle style;
  std::vector<TargetRegion> regions;
};

} // namespace bradware::ui
