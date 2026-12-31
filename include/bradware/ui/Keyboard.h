#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace bradware::ui {

bool isBlackKey(int midiNote);

struct KeyboardStyle {
  int firstMidiNote = 36;
  int lastMidiNote = 96;
  bool velocitySensitive = true;
  float fixedVelocity = 0.8f;
  float blackKeyWidthRatio = 0.60f;
  float blackKeyHeightRatio = 0.625f;
  bool shadeUnpressedWhiteKeys = true;

  juce::Colour bedColour{0xff050506};
  juce::Colour whiteKeyColour{0xfffdfdfb};
  juce::Colour whiteKeyPressedColour{0xfff6b49f};
  juce::Colour blackKeyColour{0xff0d0e13};
  juce::Colour blackKeyTopColour{0xff232326};
  juce::Colour blackKeyPressedColour{0xffd55a1d};
};

class SynthKeyboard : public juce::Component {
public:
  explicit SynthKeyboard(juce::MidiKeyboardState &state, KeyboardStyle keyboardStyle = {});
  ~SynthKeyboard() override;

  juce::Rectangle<float> keyBounds(int midiNote) const;
  int noteAt(juce::Point<float> position) const;
  void releaseHeldNote();

  void paint(juce::Graphics &g) override;
  void mouseDown(const juce::MouseEvent &e) override;
  void mouseDrag(const juce::MouseEvent &e) override;
  void mouseUp(const juce::MouseEvent &) override;

private:
  void playAt(juce::Point<float> position);

  juce::MidiKeyboardState &keyboardState;
  KeyboardStyle style;
  int whiteKeyCount = 36;
  int activeMouseNote = -1;
};

} // namespace bradware::ui
