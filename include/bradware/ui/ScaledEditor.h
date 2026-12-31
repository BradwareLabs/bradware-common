#pragma once

#include <cmath>

#include <juce_audio_processors/juce_audio_processors.h>

namespace bradware::ui {

struct ScaledCanvasConfig {
  int logicalWidth = 1280;
  int logicalHeight = 600;
  int initialWidth = 1280;
  int initialHeight = 600;
  int minWidth = 640;
  int maxWidth = 2560;
  bool showCornerResizer = true;
};

// Fixed-aspect scaled AudioProcessorEditor wrapper
template <class PanelComponent> class ScaledCanvasEditor : public juce::AudioProcessorEditor {
public:
  template <class ProcessorType>
  ScaledCanvasEditor(ProcessorType &processor, const ScaledCanvasConfig &config)
      : juce::AudioProcessorEditor(processor), panel(processor), canvasWidth(config.logicalWidth) {
    const double aspectRatio = double(config.logicalWidth) / double(config.logicalHeight);
    const int minHeight = int(std::lround(double(config.minWidth) / aspectRatio));
    const int maxHeight = int(std::lround(double(config.maxWidth) / aspectRatio));

    addAndMakeVisible(panel);
    setResizable(true, config.showCornerResizer);
    getConstrainer()->setFixedAspectRatio(aspectRatio);
    setResizeLimits(config.minWidth, minHeight, config.maxWidth, maxHeight);
    setSize(config.initialWidth, config.initialHeight);
  }

  void resized() override { panel.setTransform(juce::AffineTransform::scale(float(getWidth()) / float(canvasWidth))); }

protected:
  PanelComponent panel;
  int canvasWidth = 1;
};

} // namespace bradware::ui
