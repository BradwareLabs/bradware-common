#pragma once

#include <functional>
#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

namespace bradware::ui {

class FileDialog {
public:
  void open(juce::Component *owner, const juce::String &title, const juce::File &initialDirectory,
            const juce::String &filePatterns, std::function<void(const juce::File &)> onSelected) {
    launch(owner, title, initialDirectory, filePatterns,
           juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, std::move(onSelected));
  }

  void save(juce::Component *owner, const juce::String &title, const juce::File &initialDirectory,
            const juce::String &filePatterns, std::function<void(const juce::File &)> onSelected) {
    launch(owner, title, initialDirectory, filePatterns,
           juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles |
               juce::FileBrowserComponent::warnAboutOverwriting,
           std::move(onSelected));
  }

private:
  void launch(juce::Component *owner, const juce::String &title, const juce::File &initialDirectory,
              const juce::String &filePatterns, int dialogFlags, std::function<void(const juce::File &)> onSelected) {
    chooser = std::make_unique<juce::FileChooser>(title, initialDirectory, filePatterns);
    juce::Component::SafePointer<juce::Component> safeOwner(owner);

    chooser->launchAsync(dialogFlags, [safeOwner, callback = std::move(onSelected)](const juce::FileChooser &dialog) {
      if (safeOwner == nullptr)
        return;

      const auto selectedFile = dialog.getResult();
      if (selectedFile != juce::File{} && callback)
        callback(selectedFile);
    });
  }

  std::unique_ptr<juce::FileChooser> chooser;
};

} // namespace bradware::ui
