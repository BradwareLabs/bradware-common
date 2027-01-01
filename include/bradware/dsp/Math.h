#pragma once

#include <algorithm>
#include <cmath>

namespace bradware::dsp {

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTwoPi = 6.28318530717958647692f;

// Flush subnormal-range values to zero
inline float undenormalise(float value) { return (value > -1e-12f && value < 1e-12f) ? 0.f : value; }

inline float signValue(float value) { return value >= 0.f ? 1.f : -1.f; }

// Wrap phase into [-1, 1)
inline float wrapBipolarPhase(float phase) {
  if (phase >= 1.f)
    return phase - 2.f;

  if (phase <= -1.f)
    return phase + 2.f;

  return phase;
}

// Wrap phase into [0, 1)
inline float wrapUnitPhase(float phase) {
  if (phase >= 1.f || phase < 0.f)
    return phase - std::floor(phase);

  return phase;
}

// Clamped Pade tanh approximation
inline float fastTanh(float value) {
  const float clamped = std::clamp(value, -3.f, 3.f);
  const float squared = clamped * clamped;

  return clamped * (27.f + squared) / (27.f + 9.f * squared);
}

inline float midiToHz(float midiNote) { return 440.f * std::exp2((midiNote - 69.f) / 12.f); }

// Compute prewarped TPT one-pole gain
inline float tptGain(float cutoffHz, float sampleRateHz) {
  const float clampedCutoff = std::clamp(cutoffHz, 0.f, 0.45f * sampleRateHz);
  const float prewarpedTan = std::tan(kPi * clampedCutoff / sampleRateHz);

  return prewarpedTan / (1.f + prewarpedTan);
}

// Step one-pole TPT lowpass stage
inline float stepTPTLowpass(float input, float &state, float gain) {
  const float delta = (input - state) * gain;
  const float lowpass = delta + state;
  state = lowpass + delta;

  return lowpass;
}

} // namespace bradware::dsp
