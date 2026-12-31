#pragma once

#include <cmath>

#include "Math.h"

namespace bradware::dsp {

// Exponential one-pole parameter smoother
struct OnePoleSmoother {
  float value = 0.f;

  void reset(float initialValue) { value = initialValue; }

  float tick(float target, float coefficient) {
    value += (target - value) * coefficient;
    return value;
  }

  // Time constant to smoothing coefficient
  static float coefficientForTime(float timeSeconds, float sampleRateHz) {
    if (timeSeconds <= 0.f || sampleRateHz <= 0.f)
      return 1.f;

    return 1.f - std::exp(-1.f / (timeSeconds * sampleRateHz));
  }
};

// Fixed-duration linear parameter ramp
struct LinearRampSmoother {
  float value = 0.f;
  float increment = 0.f;
  int stepsRemaining = 0;

  void snap(float target) {
    value = target;
    increment = 0.f;
    stepsRemaining = 0;
  }

  void setTarget(float target, int steps) {
    if (steps <= 0) {
      snap(target);
      return;
    }

    increment = undenormalise((target - value) / float(steps));
    if (increment == 0.f) {
      snap(target);
      return;
    }

    stepsRemaining = steps;
  }

  bool isSmoothing() const { return stepsRemaining > 0; }

  float tick() {
    if (stepsRemaining > 0) {
      --stepsRemaining;
      value += increment;
    }

    return value;
  }
};

} // namespace bradware::dsp
