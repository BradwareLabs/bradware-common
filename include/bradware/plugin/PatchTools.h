#pragma once

#include <atomic>
#include <cmath>
#include <cstdint>
#include <deque>
#include <memory>

#include <juce_audio_processors/juce_audio_processors.h>

namespace bradware::plugin {

// Thread-safe per-parameter lock flags
class ParameterLockSet {
public:
  void resize(size_t count) {
    lockCount = count;
    locks = std::make_unique<std::atomic<bool>[]>(count);
    clearAll();
  }

  size_t size() const { return lockCount; }

  bool isLocked(size_t index) const {
    return index < lockCount && locks != nullptr && locks[index].load(std::memory_order_relaxed);
  }

  void setLocked(size_t index, bool locked) {
    if (index < lockCount && locks != nullptr)
      locks[index].store(locked, std::memory_order_relaxed);
  }

  bool toggle(size_t index) {
    if (index >= lockCount || locks == nullptr)
      return false;

    const bool next = !locks[index].load(std::memory_order_relaxed);
    locks[index].store(next, std::memory_order_relaxed);

    return next;
  }

  void clearAll() {
    if (locks == nullptr)
      return;

    for (size_t i = 0; i < lockCount; ++i)
      locks[i].store(false, std::memory_order_relaxed);
  }

private:
  std::unique_ptr<std::atomic<bool>[]> locks;
  size_t lockCount = 0;
};

// Bounded undo stack with mouse-wheel coalescing
template <class Snapshot> class UndoHistory {
public:
  explicit UndoHistory(size_t maximumSteps = 5) : maxStepCount(maximumSteps) {}

  void push(const Snapshot &before) {
    lastWheelControl = nullptr;

    entries.push_back(before);
    while (entries.size() > maxStepCount)
      entries.pop_front();
  }

  void recordWheel(const void *controlIdentifier, const Snapshot &before, uint32_t coalesceMs = 600u) {
    const uint32_t now = juce::Time::getMillisecondCounter();
    if (lastWheelControl != controlIdentifier || (now - lastWheelMilliseconds) > coalesceMs)
      push(before);

    lastWheelControl = controlIdentifier;
    lastWheelMilliseconds = now;
  }

  bool pop(Snapshot &restored) {
    if (entries.empty())
      return false;

    lastWheelControl = nullptr;
    restored = entries.back();
    entries.pop_back();

    return true;
  }

  bool canUndo() const { return !entries.empty(); }
  int count() const { return static_cast<int>(entries.size()); }
  size_t capacity() const { return maxStepCount; }
  void clear() {
    entries.clear();
    lastWheelControl = nullptr;
  }

private:
  size_t maxStepCount = 5;
  std::deque<Snapshot> entries;
  const void *lastWheelControl = nullptr;
  uint32_t lastWheelMilliseconds = 0;
};

// Batch-apply normalized parameter values, skipping unchanged or excluded indices
template <class ParamContainer, class ValueContainer, class IsExcluded>
bool applyNormalizedValues(ParamContainer &params, const ValueContainer &normalizedValues, IsExcluded &&isExcluded) {
  bool changed = false;

  const size_t count = params.size();
  for (size_t i = 0; i < count; ++i) {
    auto *param = params[i];
    if (param == nullptr || isExcluded(i))
      continue;

    const float next = juce::jlimit(0.f, 1.f, normalizedValues[i]);
    if (std::abs(param->getValue() - next) > 1e-5f) {
      param->beginChangeGesture();
      param->setValueNotifyingHost(next);
      param->endChangeGesture();
      changed = true;
    }
  }

  return changed;
}

// Gently mutate unlocked/non-danger parameters in normalized space
template <class ParamContainer, class IsExcluded, class MaxNormalized>
bool mutateParameters(ParamContainer &params, float amount, IsExcluded &&isExcluded, MaxNormalized &&maxNormalized) {
  auto &rng = juce::Random::getSystemRandom();
  bool changed = false;

  const size_t count = params.size();
  for (size_t i = 0; i < count; ++i) {
    auto *param = params[i];
    if (param == nullptr || isExcluded(i))
      continue;

    const float current = param->getValue();
    const int numSteps = param->getNumSteps();
    float next = current;

    if (param->isBoolean() || (numSteps > 1 && numSteps < 16)) {
      if (rng.nextFloat() < amount) {
        const int steps = juce::jmax(2, numSteps);
        const int currentIdx = juce::jlimit(0, steps - 1, juce::roundToInt(current * float(steps - 1)));
        const int nextIdx =
            (steps == 2) ? (1 - currentIdx) : juce::jlimit(0, steps - 1, currentIdx + (rng.nextBool() ? 1 : -1));
        next = float(nextIdx) / float(steps - 1);
      }

    } else {
      const float ceiling = juce::jlimit(0.f, 1.f, maxNormalized(i));
      const float delta = (rng.nextFloat() - rng.nextFloat()) * amount;
      next = juce::jlimit(0.f, ceiling, current + delta);
    }

    if (std::abs(next - current) > 1e-5f) {
      param->beginChangeGesture();
      param->setValueNotifyingHost(next);
      param->endChangeGesture();
      changed = true;
    }
  }

  return changed;
}

template <class ParamContainer, class IsExcluded>
bool mutateParameters(ParamContainer &params, float amount, IsExcluded &&isExcluded) {
  return mutateParameters(params, amount, std::forward<IsExcluded>(isExcluded), [](size_t) { return 1.f; });
}

} // namespace bradware::plugin
