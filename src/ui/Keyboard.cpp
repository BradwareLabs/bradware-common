#include "bradware/ui/Keyboard.h"

namespace bradware::ui {

bool isBlackKey(int midiNote) {
  const int pitchClass = midiNote % 12;
  return pitchClass == 1 || pitchClass == 3 || pitchClass == 6 || pitchClass == 8 || pitchClass == 10;
}

SynthKeyboard::SynthKeyboard(juce::MidiKeyboardState &state, KeyboardStyle keyboardStyle)
    : keyboardState(state), style(keyboardStyle) {
  whiteKeyCount = 0;
  for (int note = style.firstMidiNote; note <= style.lastMidiNote; ++note) {
    if (!isBlackKey(note))
      ++whiteKeyCount;
  }

  whiteKeyCount = juce::jmax(1, whiteKeyCount);
}

SynthKeyboard::~SynthKeyboard() { releaseHeldNote(); }

juce::Rectangle<float> SynthKeyboard::keyBounds(int midiNote) const {
  const float whiteKeyWidth = float(getWidth()) / float(whiteKeyCount);
  const float totalHeight = float(getHeight());

  int whiteKeysBefore = 0;
  for (int note = style.firstMidiNote; note < midiNote; ++note) {
    if (!isBlackKey(note))
      ++whiteKeysBefore;
  }

  const float x = float(whiteKeysBefore) * whiteKeyWidth;
  if (!isBlackKey(midiNote))
    return {x, 0.f, whiteKeyWidth, totalHeight};

  const int pitchClass = midiNote % 12;
  const float stagger = pitchClass == 1    ? -0.07f
                        : pitchClass == 3  ? 0.07f
                        : pitchClass == 6  ? -0.12f
                        : pitchClass == 10 ? 0.12f
                                           : 0.f;
  const float blackWidth = style.blackKeyWidthRatio * whiteKeyWidth;

  return {x + stagger * whiteKeyWidth - 0.5f * blackWidth, 0.f, blackWidth, totalHeight * style.blackKeyHeightRatio};
}

int SynthKeyboard::noteAt(juce::Point<float> position) const {
  // Prefer overlapping black keys first
  for (int note = style.firstMidiNote; note <= style.lastMidiNote; ++note) {
    if (isBlackKey(note) && keyBounds(note).contains(position))
      return note;
  }

  for (int note = style.firstMidiNote; note <= style.lastMidiNote; ++note) {
    if (!isBlackKey(note) && keyBounds(note).contains(position))
      return note;
  }

  return -1;
}

void SynthKeyboard::paint(juce::Graphics &g) {
  g.fillAll(style.bedColour);
  const float totalHeight = float(getHeight());

  for (int note = style.firstMidiNote; note <= style.lastMidiNote; ++note) {
    if (isBlackKey(note))
      continue;

    const auto rect = keyBounds(note).reduced(0.9f, 0.f).withTop(-4.f).withTrimmedBottom(0.5f);
    const bool isActive = keyboardState.isNoteOnForChannels(0xffff, note);
    const auto topColour = isActive ? style.whiteKeyPressedColour : style.whiteKeyColour;

    if (isActive || style.shadeUnpressedWhiteKeys) {
      g.setGradientFill(juce::ColourGradient(topColour, 0.f, totalHeight * 0.64f, topColour.darker(0.09f), 0.f,
                                             rect.getBottom(), false));
    } else {
      g.setColour(topColour);
    }

    g.fillRoundedRectangle(rect, 2.5f);
  }

  for (int note = style.firstMidiNote; note <= style.lastMidiNote; ++note) {
    if (!isBlackKey(note))
      continue;

    const auto rect = keyBounds(note).withTop(-4.f);
    const bool isActive = keyboardState.isNoteOnForChannels(0xffff, note);

    g.setColour(isActive ? style.bedColour : style.blackKeyColour);
    g.fillRoundedRectangle(rect, 2.f);
    g.setColour(isActive ? style.blackKeyPressedColour : style.blackKeyTopColour);
    g.fillRoundedRectangle(rect.reduced(2.4f, 0.f).withTrimmedBottom(7.5f), 1.5f);
  }
}

void SynthKeyboard::mouseDown(const juce::MouseEvent &e) { playAt(e.position); }
void SynthKeyboard::mouseDrag(const juce::MouseEvent &e) { playAt(e.position); }
void SynthKeyboard::mouseUp(const juce::MouseEvent &) { releaseHeldNote(); }

void SynthKeyboard::playAt(juce::Point<float> position) {
  const int note = noteAt(position);
  if (note == activeMouseNote)
    return;

  releaseHeldNote();
  activeMouseNote = note;
  if (activeMouseNote >= 0) {
    const float velocity =
        style.velocitySensitive
            ? juce::jlimit(0.1f, 1.f, position.y / juce::jmax(1.f, keyBounds(activeMouseNote).getHeight()))
            : style.fixedVelocity;
    keyboardState.noteOn(1, activeMouseNote, velocity);
  }
}

void SynthKeyboard::releaseHeldNote() {
  if (activeMouseNote >= 0)
    keyboardState.noteOff(1, activeMouseNote, 0.f);

  activeMouseNote = -1;
}

} // namespace bradware::ui
