#include <bradware/plugin/MIDILearn.h>

namespace bradware::plugin {

MIDILearnMap::MIDILearnMap() { clearAll(); }

void MIDILearnMap::configure(std::vector<std::string> targetIdentifiers, int actionStart) {
  targetIds = std::move(targetIdentifiers);
  numTargets = static_cast<int>(targetIds.size());
  firstActionTarget = std::clamp(actionStart, 0, numTargets);

  targetToSlot = std::make_unique<std::atomic<int>[]>(static_cast<size_t>(numTargets));
  targetIndexById.clear();
  targetIndexById.reserve(targetIds.size());
  for (int i = 0; i < numTargets; ++i)
    targetIndexById.emplace(targetIds[static_cast<size_t>(i)], i);

  clearAll();
  learnTarget.store(-1, std::memory_order_relaxed);
  dirty.store(false, std::memory_order_relaxed);
}

int MIDILearnMap::controllerForTarget(int target) const {
  if (target < 0 || target >= numTargets || targetToSlot == nullptr)
    return -1;

  return targetToSlot[static_cast<size_t>(target)].load(std::memory_order_relaxed);
}

bool MIDILearnMap::isMapped(int channel, int controllerNumber) const {
  if (channel < 1 || channel > kNumChannels || controllerNumber < 0 || controllerNumber >= kMaxLearnableController)
    return false;

  const size_t slotIndex = static_cast<size_t>((channel - 1) * kControllersPerChannel + controllerNumber);
  return slotToTarget[slotIndex].load(std::memory_order_relaxed) >= 0;
}

void MIDILearnMap::clearTarget(int target) {
  if (target < 0 || target >= numTargets || targetToSlot == nullptr)
    return;

  if (const int slot = targetToSlot[static_cast<size_t>(target)].exchange(-1); slot >= 0)
    slotToTarget[static_cast<size_t>(slot)].store(-1, std::memory_order_relaxed);

  dirty.store(true, std::memory_order_relaxed);
}

void MIDILearnMap::clearAll() {
  for (auto &slot : slotToTarget)
    slot.store(-1, std::memory_order_relaxed);

  if (targetToSlot != nullptr) {
    for (int i = 0; i < numTargets; ++i)
      targetToSlot[static_cast<size_t>(i)].store(-1, std::memory_order_relaxed);
  }

  lastControllerValues.fill(0);
}

juce::String MIDILearnMap::serialize() const {
  juce::StringArray entries;

  for (size_t slot = 0; slot < kNumSlots; ++slot) {
    const int target = slotToTarget[slot].load(std::memory_order_relaxed);

    if (target >= 0 && target < numTargets)
      entries.add(juce::String(static_cast<int>(slot)) + "=" +
                  juce::String::fromUTF8(targetIds[static_cast<size_t>(target)].c_str()));
  }

  return entries.joinIntoString(";");
}

void MIDILearnMap::load(const juce::String &serializedText) {
  clearAll();

  if (targetToSlot == nullptr)
    return;

  for (const auto &entry : juce::StringArray::fromTokens(serializedText, ";", "")) {
    const int slot = entry.upToFirstOccurrenceOf("=", false, false).getIntValue();
    const auto name = entry.fromFirstOccurrenceOf("=", false, false).trim();

    if (slot < 0 || slot >= int(kNumSlots) || (slot % kControllersPerChannel) >= kMaxLearnableController)
      continue;

    if (const auto it = targetIndexById.find(name.toStdString()); it != targetIndexById.end()) {
      slotToTarget[static_cast<size_t>(slot)].store(it->second, std::memory_order_relaxed);
      targetToSlot[static_cast<size_t>(it->second)].store(slot, std::memory_order_relaxed);
    }
  }
}

void MIDILearnMap::saveIfDirty(const juce::File &mapFile) {
  if (!dirty.exchange(false))
    return;

  mapFile.getParentDirectory().createDirectory();
  mapFile.replaceWithText(serialize());
}

} // namespace bradware::plugin
