#pragma once

#include <functional>
#include <vector>

#include <bradware/ui/FileDialog.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace bradware::ui {

struct PresetBrowserEntry {
  juce::String name;
  juce::String category;
  bool isFactory = false;
};

struct PresetBrowserStyle {
  int width = 920;
  int height = 440;
  int columnCount = 4;
  int rowHeight = 28;
  int padding = 14;

  juce::Colour backgroundColour{0xff1b1c20};
  juce::Colour gridBackgroundColour{0xff141518};
  juce::Colour cellBackgroundColour{0xff202126};
  juce::Colour tabBackgroundColour{0xff25262b};
  juce::Colour tabHoverColour{0xff383a42};
  juce::Colour searchBackgroundColour{0xff050506};
  juce::Colour buttonBackgroundColour{0xff17181b};
  juce::Colour accentColour{0xffd55a1d};
  juce::Colour ruleColour{0xffa9abb1};
  juce::Colour textColour{0xffd1d8ef};
  juce::Colour activeTextColour{0xff1d1a19};
};

struct PresetBrowserConfig {
  juce::StringArray categories;
  juce::String presetFilePattern;
  juce::String bankFilePattern;
  juce::String bankDialogDescription{"bank"};

  std::function<int()> getPresetCount;
  std::function<PresetBrowserEntry(int index)> getPreset;
  std::function<int()> getActivePresetIndex;
  std::function<void(int index)> onSelectPreset;
  std::function<void(int delta)> onFallbackStep;

  std::function<juce::File()> getUserPresetFolder;
  std::function<juce::File()> getUserBankFolder;
  std::function<void()> onOpenFolder;

  std::function<bool(const juce::File &file)> onSavePreset;
  std::function<bool(const juce::File &file)> onLoadPreset;
  std::function<bool(const juce::File &file)> onExportBank;
  std::function<bool(const juce::File &file)> onImportBank;
  std::function<bool()> canImportBank;
  std::function<void(const juce::String &message)> onStatus;
};

// Tabbed, searchable preset browser overlay
class PresetBrowser : public juce::Component {
public:
  PresetBrowser(PresetBrowserConfig browserConfig, PresetBrowserStyle browserStyle = {});

  void paint(juce::Graphics &g) override;
  void resized() override;
  void visibilityChanged() override;

  public:
  void centerInParent();
  void parentHierarchyChanged() override;
  void parentSizeChanged() override;

  void refresh();
  void step(int delta);
  void sync();

private:
  struct Tab : public juce::Button {
    Tab(const juce::String &title, const PresetBrowserStyle &tabStyle) : juce::Button(title), style(tabStyle) {}
    void paintButton(juce::Graphics &g, bool over, bool isDown) override;
    const PresetBrowserStyle &style;
  };

  struct Grid : public juce::Component {
    explicit Grid(PresetBrowser &owner) : browser(owner) {}
    void paint(juce::Graphics &g) override;
    void mouseDown(const juce::MouseEvent &e) override;
    PresetBrowser &browser;
  };

  void reveal();
  void notifyStatus(const juce::String &message) const;
  void launchSaveDialog(const juce::String &targetCategory);

  PresetBrowserConfig config;
  PresetBrowserStyle style;
  int highlighted = -1;

  Grid grid{*this};
  juce::Viewport viewport;
  juce::TextEditor searchBox;
  juce::OwnedArray<Tab> tabs;

  juce::TextButton saveButton{"Save Preset..."};
  juce::TextButton loadPresetButton{"Load Preset..."};
  juce::TextButton openFolderButton{"Open Folder"};
  juce::TextButton exportBankButton{"Export Bank..."};
  juce::TextButton importBankButton{"Import Bank..."};
  juce::TextButton closeButton{"Close"};

  FileDialog fileDialog;
  juce::String selectedCategory{"All"};
  std::vector<int> visibleIndices;
};

} // namespace bradware::ui
