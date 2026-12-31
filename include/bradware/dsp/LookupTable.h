#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace bradware::dsp {

// Piecewise-linear lookup over [0, 1]
template <size_t N> inline float lookupTable(const float (&breakpoints)[N], float normalizedInput) {
  static_assert(N >= 2, "Lookup table requires at least two breakpoints");

  const float scaledIndex = std::clamp(normalizedInput, 0.f, 1.f) * float(N - 1);
  const int lowerIndex = std::min(int(scaledIndex), int(N) - 2);
  const float fraction = scaledIndex - float(lowerIndex);

  return breakpoints[lowerIndex] + fraction * (breakpoints[lowerIndex + 1] - breakpoints[lowerIndex]);
}

// Log-spaced lookup for frequency/time curves
template <size_t N> inline float logSpacedLookupTable(const float (&breakpoints)[N], float normalizedInput) {
  static_assert(N >= 2, "Lookup table requires at least two breakpoints");

  const float scaledIndex = std::clamp(normalizedInput, 0.f, 1.f) * float(N - 1);
  const int lowerIndex = std::min(int(scaledIndex), int(N) - 2);
  const float fraction = scaledIndex - float(lowerIndex);

  return breakpoints[lowerIndex] * std::pow(breakpoints[lowerIndex + 1] / breakpoints[lowerIndex], fraction);
}

// Uniform table with precomputed slopes
template <size_t N> struct UniformLookupTable {
  static_assert(N >= 2, "UniformLookupTable requires at least two entries");

  std::array<float, N> values{};
  std::array<float, N - 1> slopes{};

  // Precompute segment deltas after filling
  void computeSlopes() {
    for (size_t index = 1; index < N; ++index)
      slopes[index - 1] = values[index] - values[index - 1];
  }

  // Evaluate at floating-point table index
  float evaluate(float tablePosition) const {
    if (tablePosition <= 0.f)
      return values[0];

    const int baseIndex = int(tablePosition);
    if (baseIndex >= int(N) - 1)
      return values[N - 1];

    return values[size_t(baseIndex)] + (tablePosition - float(baseIndex)) * slopes[size_t(baseIndex)];
  }
};

} // namespace bradware::dsp
