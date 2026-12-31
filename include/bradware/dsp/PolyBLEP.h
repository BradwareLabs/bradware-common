#pragma once

namespace bradware::dsp {

// PolyBLEP residual for unit phase
inline float polyBLEP(float phase, float phaseIncrement) {
  if (phase < phaseIncrement) {
    phase /= phaseIncrement;
    return phase + phase - phase * phase - 1.f;
  }

  if (phase > 1.f - phaseIncrement) {
    phase = (phase - 1.f) / phaseIncrement;
    return phase * phase + phase + phase + 1.f;
  }

  return 0.f;
}

// Band-limited sawtooth over [0, 1)
inline float polyBLEPSaw(float phase, float phaseIncrement) {
  return 2.f * phase - 1.f - polyBLEP(phase, phaseIncrement);
}

// Band-limited pulse over [0, 1)
inline float polyBLEPPulse(float phase, float phaseIncrement, float pulseWidth) {
  float fallPhase = phase + 1.f - pulseWidth;
  if (fallPhase >= 1.f)
    fallPhase -= 1.f;

  return (phase < pulseWidth ? 1.f : -1.f) + polyBLEP(phase, phaseIncrement) - polyBLEP(fallPhase, phaseIncrement);
}

} // namespace bradware::dsp
