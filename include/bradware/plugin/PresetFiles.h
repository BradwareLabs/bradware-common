#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include <juce_core/juce_core.h>

namespace bradware::plugin {

inline juce::File withExtensionSafe(const juce::File &chosen, const juce::String &extensionWithoutDot) {
  return chosen.hasFileExtension(extensionWithoutDot)
             ? chosen
             : chosen.getSiblingFile(chosen.getFileName() + "." + extensionWithoutDot);
}

inline juce::File appDataPresetFolder(const juce::String &pluginFolderName) {
  return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
      .getChildFile(pluginFolderName)
      .getChildFile("Presets");
}

inline juce::File appDataBankFolder(const juce::String &pluginFolderName) {
  return appDataPresetFolder(pluginFolderName).getSiblingFile("Banks");
}

inline const juce::StringArray &defaultPresetCategories() {
  static const juce::StringArray categories{"Bass",  "Lead",  "Brass", "Strings", "Pad",    "Keys",
                                            "Organ", "Pluck", "Bell",  "Sync",    "Motion", "FX"};
  return categories;
}

inline void ensurePresetFolders(const juce::File &presetRoot, const juce::File &bankRoot,
                                const juce::StringArray &categories) {
  presetRoot.createDirectory();
  for (const auto &categoryName : categories)
    presetRoot.getChildFile(categoryName).createDirectory();

  bankRoot.createDirectory();
}

template <class PatchT> struct UserPresetRecord {
  juce::String name;
  juce::String category;
  juce::File file;
  PatchT data{};
};

// mtime/size-cached scanner for categorized + root user preset files
template <class PatchT> class UserPresetScanner {
public:
  template <class UnpackFn>
  std::vector<UserPresetRecord<PatchT>> scan(const juce::File &presetRoot, const juce::String &extensionWithDot,
                                             const juce::StringArray &categories, UnpackFn &&unpack) {
    std::vector<UserPresetRecord<PatchT>> results;
    std::unordered_map<std::string, CachedEntry> nextCache;

    if (!presetRoot.isDirectory()) {
      cache.swap(nextCache);
      return results;
    }

    auto matchesExt = [&](const juce::File &file) {
      return file.getFileExtension().equalsIgnoreCase(extensionWithDot);
    };

    auto addFile = [&](const juce::File &file, const juce::String &categoryName) {
      const auto key = file.getFullPathName().toStdString();
      const auto modTime = file.getLastModificationTime().toMilliseconds();
      const auto fileSize = file.getSize();

      CachedEntry cached{};

      if (const auto it = cache.find(key);
          it != cache.end() && it->second.modificationTime == modTime && it->second.fileSize == fileSize) {
        cached = it->second;

      } else {
        if (!unpack(file.loadFileAsString().trim(), cached.data))
          return;

        cached.modificationTime = modTime;
        cached.fileSize = fileSize;
      }

      nextCache[key] = cached;
      results.push_back({file.getFileNameWithoutExtension(), categoryName, file, cached.data});
    };

    for (const auto &categoryName : categories) {
      const auto directory = presetRoot.getChildFile(categoryName);
      if (!directory.isDirectory())
        continue;

      juce::Array<juce::File> files;

      for (const auto &file : directory.findChildFiles(juce::File::findFiles, true, "*")) {
        if (matchesExt(file))
          files.add(file);
      }

      files.sort();
      for (const auto &file : files)
        addFile(file, categoryName);
    }

    juce::Array<juce::File> looseFiles;

    for (const auto &file : presetRoot.findChildFiles(juce::File::findFiles, false, "*")) {
      if (matchesExt(file))
        looseFiles.add(file);
    }

    looseFiles.sort();
    for (const auto &file : looseFiles)
      addFile(file, {});

    cache.swap(nextCache);
    return results;
  }

private:
  struct CachedEntry {
    juce::int64 modificationTime = 0;
    juce::int64 fileSize = 0;
    PatchT data{};
  };

  std::unordered_map<std::string, CachedEntry> cache;
};

} // namespace bradware::plugin
