#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <juce_core/juce_core.h>

namespace bradware::plugin {

enum class MIDILearnResult { Unmapped, Consumed, ParameterChanged };

// Lock-free MIDI CC learn map and audio-to-UI action queue
class MIDILearnMap {
public:
  static constexpr int kNumChannels = 16;
  static constexpr int kControllersPerChannel = 128;
  static constexpr int kMaxLearnableController = 120;
  static constexpr size_t kNumSlots = size_t(kNumChannels * kControllersPerChannel);

  MIDILearnMap();

  // Register stable target IDs; targets >= actionStart enqueue actions on rising edge
  void configure(std::vector<std::string> targetIdentifiers, int actionStart);

  int targetCount() const { return numTargets; }
  int actionTargetStart() const { return firstActionTarget; }

  int armedTarget() const { return learnTarget.load(std::memory_order_relaxed); }
  void armTarget(int target) { learnTarget.store(target, std::memory_order_relaxed); }
  void cancelLearn() { learnTarget.store(-1, std::memory_order_relaxed); }

  int controllerForTarget(int target) const; // (channel - 1) * 128 + cc, or -1
  bool isMapped(int channel, int controllerNumber) const;
  void clearTarget(int target);
  void clearAll();

  // Audio thread: returns ParameterChanged if onParameter(target, norm01) applied a change
  template <class OnParameter>
  MIDILearnResult handleController(int channel, int controllerNumber, int value, OnParameter &&onParameter) {
    if (channel < 1 || channel > kNumChannels || controllerNumber < 0 || controllerNumber >= kMaxLearnableController)
      return MIDILearnResult::Unmapped;

    const int slot = (channel - 1) * kControllersPerChannel + controllerNumber;
    const size_t slotIndex = static_cast<size_t>(slot);

    if (const int targetToBind = learnTarget.exchange(-1); targetToBind >= 0 && targetToBind < numTargets) {
      const size_t bindIndex = static_cast<size_t>(targetToBind);

      if (const int previousSlot = targetToSlot[bindIndex].exchange(-1); previousSlot >= 0)
        slotToTarget[static_cast<size_t>(previousSlot)].store(-1, std::memory_order_relaxed);

      if (const int displacedTarget = slotToTarget[slotIndex].exchange(targetToBind);
          displacedTarget >= 0 && displacedTarget < numTargets) {
        targetToSlot[static_cast<size_t>(displacedTarget)].store(-1, std::memory_order_relaxed);
      }

      targetToSlot[bindIndex].store(slot, std::memory_order_relaxed);
      lastControllerValues[slotIndex] = static_cast<uint8_t>(value);
      dirty.store(true, std::memory_order_relaxed);
    }

    const int target = slotToTarget[slotIndex].load(std::memory_order_relaxed);
    if (target < 0)
      return MIDILearnResult::Unmapped;

    const bool risingEdge = value >= 64 && lastControllerValues[slotIndex] < 64;
    lastControllerValues[slotIndex] = static_cast<uint8_t>(value);

    if (target < firstActionTarget) {
      const float normalized = float(value) / 127.f;
      return onParameter(target, normalized) ? MIDILearnResult::ParameterChanged : MIDILearnResult::Consumed;
    }

    if (risingEdge) {
      const auto writeScope = actionFifo.write(1);
      if (writeScope.blockSize1 > 0)
        actionQueue[static_cast<size_t>(writeScope.startIndex1)] = target - firstActionTarget;
    }

    return MIDILearnResult::Consumed;
  }

  // Message thread: drain queued action indices
  template <class OnAction> void drainActions(OnAction &&onAction) {
    while (actionFifo.getNumReady() > 0) {
      int actionIndex = 0;
      {
        const auto readScope = actionFifo.read(1);
        actionIndex = actionQueue[static_cast<size_t>(readScope.startIndex1)];
      }

      onAction(actionIndex);
    }
  }

  juce::String serialize() const;
  void load(const juce::String &serializedText);
  void saveIfDirty(const juce::File &mapFile);

private:
  std::vector<std::string> targetIds;
  std::unordered_map<std::string, int> targetIndexById;
  int numTargets = 0;
  int firstActionTarget = 0;

  std::array<std::atomic<int>, kNumSlots> slotToTarget{};
  std::unique_ptr<std::atomic<int>[]> targetToSlot;
  std::array<uint8_t, kNumSlots> lastControllerValues{};

  std::atomic<int> learnTarget{-1};
  std::atomic<bool> dirty{false};

  juce::AbstractFifo actionFifo{64};
  std::array<int, 64> actionQueue{};
};

} // namespace bradware::plugin
