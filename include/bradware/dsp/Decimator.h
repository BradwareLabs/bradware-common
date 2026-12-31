#pragma once

#include <algorithm>
#include <cmath>

#include "Math.h"

namespace bradware::dsp {

// 2:1 Blackman half-band FIR decimator
template <int TapCount = 47> struct HalfBandDecimator {
  static_assert(TapCount >= 3 && (TapCount % 2) == 1, "TapCount must be odd and >= 3");

  static constexpr int kTapCount = TapCount;
  static constexpr int kHalfTap = TapCount / 2;

  float kernel[TapCount] = {};
  float delayLine[TapCount] = {};
  int writeIndex = 0;

  HalfBandDecimator() {
    float coefficientSum = 0.f;

    for (int i = 0; i < TapCount; ++i) {
      const float offset = float(i - kHalfTap);
      const float sinc = i == kHalfTap ? 0.5f : std::sin(0.5f * kPi * offset) / (kPi * offset);
      const float window = 0.42f - 0.5f * std::cos(kTwoPi * float(i) / float(TapCount - 1)) +
                           0.08f * std::cos(2.f * kTwoPi * float(i) / float(TapCount - 1));

      coefficientSum += kernel[i] = sinc * window;
    }

    // Normalize kernel for unity DC
    for (auto &coefficient : kernel)
      coefficient /= coefficientSum;
  }

  void reset() {
    std::fill(delayLine, delayLine + TapCount, 0.f);
    writeIndex = 0;
  }

  void push(float sample) {
    delayLine[writeIndex] = sample;
    writeIndex = (writeIndex + 1) % TapCount;
  }

  // Decimate oversampled pair to one sample
  float process(float sample0, float sample1) {
    push(sample0);
    push(sample1);

    float output = 0.f;
    int readIndex = writeIndex;

    for (int i = 0; i < TapCount; ++i) {
      output += kernel[i] * delayLine[readIndex];
      if (++readIndex == TapCount)
        readIndex = 0;
    }

    return output;
  }
};

} // namespace bradware::dsp
