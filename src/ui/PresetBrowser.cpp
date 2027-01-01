#include <bradware/ui/PresetBrowser.h>
#include <bradware/ui/Typography.h>

namespace bradware::ui {

PresetBrowser::PresetBrowser(PresetBrowserConfig browserConfig, PresetBrowserStyle browserStyle)
    : config(std::move(browserConfig)), style(browserStyle) {
  setOpaque(true);
  grid.setOpaque(true);

  juce::StringArray tabNames{"All", "Factory"};
  if (config.categories.isEmpty())
    tabNames.add("User");
  else
    tabNames.addArray(config.categories);

  for (const auto &tabName : tabNames) {
    auto *tab = tabs.add(new Tab(tabName, style));
    tab->onClick = [this, tab] {
      selectedCategory = tab->getButtonText();
      refresh();
    };
    addAndMakeVisible(tab);
  }

  searchBox.setTextToShowWhenEmpty("Search presets...", juce::Colours::grey);
  searchBox.setColour(juce::TextEditor::backgroundColourId, style.searchBackgroundColour);
  searchBox.setColour(juce::TextEditor::outlineColourId, style.ruleColour.withAlpha(0.35f));
  searchBox.setColour(juce::TextEditor::focusedOutlineColourId, style.accentColour);
  searchBox.setColour(juce::TextEditor::textColourId, style.textColour);
  searchBox.setJustification(juce::Justification::centredLeft);
  searchBox.setIndents(8, 0);
  searchBox.onTextChange = [this] { refresh(); };
  searchBox.onEscapeKey = [this] { setVisible(false); };
  addAndMakeVisible(searchBox);

  viewport.setViewedComponent(&grid, false);
  viewport.setScrollBarsShown(true, false);
  addAndMakeVisible(viewport);

  saveButton.onClick = [this] {
    if (!config.onSavePreset || !config.getUserPresetFolder)
      return;

    if (config.categories.isEmpty()) {
      launchSaveDialog({});
      return;
    }

    if (config.categories.contains(selectedCategory)) {
      launchSaveDialog(selectedCategory);
      return;
    }

    juce::PopupMenu menu;
    for (int i = 0; i < config.categories.size(); ++i)
      menu.addItem(i + 1, config.categories[i]);

    juce::Component::SafePointer<PresetBrowser> safe(this);
    const auto categoryNames = config.categories;
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&saveButton), [safe, categoryNames](int picked) {
      if (safe != nullptr && picked > 0 && picked <= categoryNames.size())
        safe->launchSaveDialog(categoryNames[picked - 1]);
    });
  };

  loadPresetButton.onClick = [this] {
    if (!config.onLoadPreset || !config.getUserPresetFolder)
      return;

    auto directory = config.categories.contains(selectedCategory)
                         ? config.getUserPresetFolder().getChildFile(selectedCategory)
                         : config.getUserPresetFolder();
    directory.createDirectory();

    fileDialog.open(this, "Load preset", directory, config.presetFilePattern, [this](const juce::File &file) {
      if (config.onLoadPreset(file)) {
        notifyStatus("Good");
        refresh();

      } else
        notifyStatus("Err");
    });
  };

  openFolderButton.onClick = [this] {
    if (config.onOpenFolder)
      config.onOpenFolder();
  };

  exportBankButton.onClick = [this] {
    if (!config.onExportBank || !config.getUserBankFolder)
      return;

    auto directory = config.getUserBankFolder();
    directory.createDirectory();
    fileDialog.save(this, "Export " + config.bankDialogDescription, directory, config.bankFilePattern,
                    [this](const juce::File &file) { notifyStatus(config.onExportBank(file) ? "Good" : "Err"); });
  };

  importBankButton.onClick = [this] {
    if (!config.onImportBank || !config.getUserBankFolder)
      return;

    if (config.canImportBank && !config.canImportBank()) {
      notifyStatus("Prot");
      return;
    }

    auto directory = config.getUserBankFolder();
    directory.createDirectory();
    fileDialog.open(this, "Import " + config.bankDialogDescription, directory, config.bankFilePattern,
                    [this](const juce::File &file) {
                      if (config.onImportBank(file)) {
                        notifyStatus("Good");
                        refresh();
                      } else
                        notifyStatus("Err");
                    });
  };

  closeButton.onClick = [this] { setVisible(false); };

  if (config.onSavePreset)
    addAndMakeVisible(saveButton);

  if (config.onLoadPreset)
    addAndMakeVisible(loadPresetButton);

  if (config.onOpenFolder)
    addAndMakeVisible(openFolderButton);

  if (config.onExportBank && config.bankFilePattern.isNotEmpty())
    addAndMakeVisible(exportBankButton);

  if (config.onImportBank && config.bankFilePattern.isNotEmpty())
    addAndMakeVisible(importBankButton);

  addAndMakeVisible(closeButton);

  for (auto *button : {&saveButton, &loadPresetButton, &openFolderButton,
                       &exportBankButton, &importBankButton, &closeButton}) {
    button->setColour(juce::TextButton::buttonColourId, style.buttonBackgroundColour);
    button->setColour(juce::TextButton::textColourOffId, style.textColour);
  }
}

void PresetBrowser::notifyStatus(const juce::String &message) const {
  if (config.onStatus)
    config.onStatus(message);
}

void PresetBrowser::launchSaveDialog(const juce::String &targetCategory) {
  auto directory = targetCategory.isNotEmpty() ? config.getUserPresetFolder().getChildFile(targetCategory)
                                               : config.getUserPresetFolder();
  directory.createDirectory();
  const juce::String title = targetCategory.isNotEmpty() ? ("Save preset in " + targetCategory) : "Save preset";

  fileDialog.save(this, title, directory, config.presetFilePattern, [this](const juce::File &file) {
    if (config.onSavePreset(file)) {
      notifyStatus("Good");
      refresh();
    } else
      notifyStatus("Err");
  });
}

void PresetBrowser::centerInParent() {
  if (auto *parent = getParentComponent())
    setBounds(parent->getLocalBounds().withSizeKeepingCentre(style.width, style.height));
}

void PresetBrowser::parentHierarchyChanged() { centerInParent(); }
void PresetBrowser::parentSizeChanged() { centerInParent(); }

void PresetBrowser::visibilityChanged() {
  if (isVisible()) {
    centerInParent();
    refresh();
  }
}

void PresetBrowser::paint(juce::Graphics &g) {
  g.fillAll(style.backgroundColour);
  const auto rect = getLocalBounds().toFloat();
  g.setColour(style.accentColour);
  g.fillRect(rect.getX(), rect.getY(), rect.getWidth(), 3.f);
  g.setColour(style.ruleColour.withAlpha(0.45f));
  g.drawRect(rect.reduced(0.5f), 1.f);
}

void PresetBrowser::resized() {
  const int innerWidth = getWidth() - style.padding * 2;
  const int topY = style.padding;
  const int rowHeight = 23;
  const int gap = 6;

  int x = getWidth() - style.padding;
  auto placeRight = [&](juce::Component &c, int width) {
    if (!c.isVisible())
      return;

    x -= width;
    c.setBounds(x, topY, width, rowHeight);
    x -= gap;
  };

  placeRight(closeButton, 66);
  placeRight(importBankButton, 104);
  placeRight(exportBankButton, 104);
  placeRight(openFolderButton, 100);
  placeRight(loadPresetButton, 104);
  placeRight(saveButton, 104);
  searchBox.setBounds(style.padding, topY, juce::jmax(120, x - style.padding - 4), rowHeight);

  const int tabTop = topY + rowHeight + 10;
  const int tabHeight = 26;
  const int tabSpacing = 4;
  const int tabCount = tabs.size();
  const int tabWidth = tabCount > 0 ? (innerWidth - tabSpacing * (tabCount - 1)) / tabCount : 0;
  for (int i = 0; i < tabCount; ++i)
    tabs[i]->setBounds(style.padding + i * (tabWidth + tabSpacing), tabTop, tabWidth, tabHeight);

  const int viewTop = tabTop + tabHeight + 10;
  viewport.setBounds(style.padding, viewTop, innerWidth, juce::jmax(40, getHeight() - viewTop - style.padding));

  refresh();
}

void PresetBrowser::refresh() {
  for (auto *tab : tabs) {
    tab->setToggleState(tab->getButtonText() == selectedCategory, juce::dontSendNotification);
    tab->repaint();
  }

  visibleIndices.clear();
  const auto query = searchBox.getText().trim();
  const int totalCount = config.getPresetCount ? config.getPresetCount() : 0;

  for (int i = 0; i < totalCount; ++i) {
    const auto entry = config.getPreset(i);
    const bool categoryMatches = (selectedCategory == "All") || (selectedCategory == "Factory" && entry.isFactory) ||
                                 (selectedCategory == "User" && !entry.isFactory) ||
                                 (entry.category == selectedCategory);

    if (!categoryMatches)
      continue;

    const juce::String categoryLabel =
        entry.category.isNotEmpty() ? entry.category : (entry.isFactory ? juce::String("Factory") : juce::String());

    if (query.isNotEmpty() && !entry.name.containsIgnoreCase(query) && !categoryLabel.containsIgnoreCase(query))
      continue;

    visibleIndices.push_back(i);
  }

  const int columns = juce::jmax(1, style.columnCount);
  const int viewWidth = juce::jmax(200, viewport.getWidth() - viewport.getScrollBarThickness());
  const int rows = (static_cast<int>(visibleIndices.size()) + columns - 1) / columns;
  grid.setSize(viewWidth, juce::jmax(viewport.getHeight(), rows * style.rowHeight));
  highlighted = config.getActivePresetIndex ? config.getActivePresetIndex() : -1;
  reveal();

  grid.repaint();
}

void PresetBrowser::step(int delta) {
  if (visibleIndices.empty()) {
    if (config.onFallbackStep)
      config.onFallbackStep(delta);
    sync();

    return;
  }

  const int currentIndex = config.getActivePresetIndex ? config.getActivePresetIndex() : -1;
  int pos = -1;
  for (int i = 0; i < static_cast<int>(visibleIndices.size()); ++i) {
    if (visibleIndices[static_cast<size_t>(i)] == currentIndex) {
      pos = i;
      break;
    }
  }

  const int count = static_cast<int>(visibleIndices.size());
  const int nextPos = pos < 0 ? (delta > 0 ? 0 : count - 1) : (pos + delta + count) % count;
  const int nextPreset = visibleIndices[static_cast<size_t>(nextPos)];
  if (config.onSelectPreset)
    config.onSelectPreset(nextPreset);

  highlighted = nextPreset;
  reveal();

  grid.repaint();
}

void PresetBrowser::sync() {
  const int current = config.getActivePresetIndex ? config.getActivePresetIndex() : -1;
  if (current == highlighted)
    return;

  highlighted = current;
  reveal();

  grid.repaint();
}

void PresetBrowser::reveal() {
  if (highlighted < 0 || viewport.getHeight() <= 0)
    return;

  const int columns = juce::jmax(1, style.columnCount);
  for (int i = 0; i < static_cast<int>(visibleIndices.size()); ++i) {
    if (visibleIndices[static_cast<size_t>(i)] == highlighted) {
      const int row = i / columns;
      const int y0 = row * style.rowHeight;
      const int y1 = y0 + style.rowHeight;
      const int viewTop = viewport.getViewPositionY();

      if (y0 < viewTop)
        viewport.setViewPosition(0, y0);

      else if (y1 > viewTop + viewport.getHeight())
        viewport.setViewPosition(0, y1 - viewport.getHeight());

      break;
    }
  }
}

void PresetBrowser::Tab::paintButton(juce::Graphics &g, bool over, bool) {
  const bool active = getToggleState();
  const auto rect = getLocalBounds().toFloat().reduced(0.5f);

  g.setColour(active ? style.accentColour : (over ? style.tabHoverColour : style.tabBackgroundColour));
  g.fillRoundedRectangle(rect, 3.f);
  g.setColour(active ? style.activeTextColour : style.textColour);
  g.setFont(panelFont(11.5f));
  g.drawFittedText(getButtonText(), getLocalBounds(), juce::Justification::centred, 1);
}

void PresetBrowser::Grid::paint(juce::Graphics &g) {
  g.fillAll(browser.style.gridBackgroundColour);

  if (browser.visibleIndices.empty()) {
    g.setColour(browser.style.ruleColour);
    g.setFont(panelFont(13.f));
    g.drawText("No presets in this category.", getLocalBounds(), juce::Justification::centred);
    return;
  }

  const int columns = juce::jmax(1, browser.style.columnCount);
  const int cellWidth = getWidth() / columns;
  const bool showCategory = browser.selectedCategory == "All";

  for (int i = 0; i < static_cast<int>(browser.visibleIndices.size()); ++i) {
    const int column = i % columns;
    const int row = i / columns;
    const int presetIndex = browser.visibleIndices[static_cast<size_t>(i)];
    const auto entry = browser.config.getPreset(presetIndex);
    const juce::Rectangle<int> cell(column * cellWidth + 2, row * browser.style.rowHeight + 2, cellWidth - 4,
                                    browser.style.rowHeight - 4);
    const bool selected = presetIndex == browser.highlighted;

    g.setColour(selected ? browser.style.accentColour : browser.style.cellBackgroundColour);
    g.fillRoundedRectangle(cell.toFloat(), 2.5f);

    g.setColour(selected ? browser.style.activeTextColour : browser.style.textColour);
    g.setFont(panelFont(11.5f));
    const juce::String badgeText =
        entry.category.isNotEmpty() ? entry.category : (entry.isFactory ? juce::String("Factory") : juce::String());
    const int badgeWidth = showCategory && badgeText.isNotEmpty() ? 52 : 0;
    g.drawFittedText(entry.name, cell.reduced(8, 0).withTrimmedRight(badgeWidth), juce::Justification::centredLeft, 1);

    if (badgeWidth > 0) {
      g.setColour(selected ? browser.style.activeTextColour.withAlpha(0.75f)
                           : browser.style.ruleColour.withAlpha(0.7f));
      g.setFont(panelFont(10.f));
      g.drawFittedText(badgeText, cell.reduced(6, 0).removeFromRight(badgeWidth),
                       juce::Justification::centredRight, 1);
    }
  }
}

void PresetBrowser::Grid::mouseDown(const juce::MouseEvent &e) {
  if (browser.visibleIndices.empty())
    return;

  const int columns = juce::jmax(1, browser.style.columnCount);
  const int cellWidth = juce::jmax(1, getWidth() / columns);
  const int column = juce::jlimit(0, columns - 1, e.x / cellWidth);
  const int row = e.y / browser.style.rowHeight;
  const int index = row * columns + column;
  if (index < 0 || index >= static_cast<int>(browser.visibleIndices.size()))
    return;

  const int presetIndex = browser.visibleIndices[static_cast<size_t>(index)];
  if (browser.config.onSelectPreset)
    browser.config.onSelectPreset(presetIndex);

  browser.highlighted = presetIndex;

  repaint();
}

} // namespace bradware::ui
