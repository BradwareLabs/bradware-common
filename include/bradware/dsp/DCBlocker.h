#pragma once

#include <cmath>

#include "Math.h"

namespace bradware::dsp {

// First-order highpass DC blocker
struct DCBlocker {
  float prevInput = 0.f;
  float prevOutput = 0.f;
  float coefficient = 0.9995f;

  void reset() {
    prevInput = 0.f;
    prevOutput = 0.f;
  }

  void setCoefficient(float newCoefficient) { coefficient = newCoefficient; }

  // Derive pole from cutoff frequency
  void setCutoff(float cutoffHz, float sampleRateHz) {
    if (sampleRateHz <= 0.f)
      return;

    coefficient = std::exp(-kTwoPi * cutoffHz / sampleRateHz);
  }

  float process(float input) {
    const float output = undenormalise(input - prevInput + coefficient * prevOutput);
    prevInput = input;
    prevOutput = output;

    return output;
  }
};

} // namespace bradware::dsp
