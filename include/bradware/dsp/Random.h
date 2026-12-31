#pragma once

#include <cstdint>

namespace bradware::dsp {

// Fast deterministic 32-bit xorshift PRNG
struct Xorshift32 {
  static constexpr uint32_t kDefaultSeed = 0x9e3779b9u;

  uint32_t state = kDefaultSeed;

  constexpr explicit Xorshift32(uint32_t initialSeed = kDefaultSeed)
      : state(initialSeed != 0u ? initialSeed : kDefaultSeed) {}

  void seed(uint32_t newSeed) { state = newSeed != 0u ? newSeed : kDefaultSeed; }

  uint32_t nextUint() {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;

    return state;
  }

  // Bipolar float in [-1, 1)
  float nextBipolar() { return float(int32_t(nextUint())) * (1.f / 2147483648.f); }

  // Unipolar float in [0, 1)
  float nextUnipolar() { return float(nextUint() >> 8) * (1.f / 16777216.f); }
};

} // namespace bradware::dsp
