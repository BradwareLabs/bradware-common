cmake_minimum_required(VERSION 3.22)
project(bradware_common VERSION 1.0 LANGUAGES CXX)

add_library(bradware_dsp INTERFACE)
add_library(bradware::dsp ALIAS bradware_dsp)
target_include_directories(bradware_dsp INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(bradware_dsp INTERFACE cxx_std_17)

if (TARGET juce::juce_audio_processors)
  add_library(bradware_plugin INTERFACE)
  add_library(bradware::plugin ALIAS bradware_plugin)

  target_sources(bradware_plugin INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/MIDILearn.cpp"
  )
  target_include_directories(bradware_plugin INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
  target_compile_features(bradware_plugin INTERFACE cxx_std_17)
  target_link_libraries(bradware_plugin INTERFACE
    juce::juce_audio_processors
  )
endif()

if (TARGET juce::juce_gui_basics)
  juce_add_binary_data(bradware_assets
    NAMESPACE BradwareAssets
    HEADER_NAME BradwareAssets.h
    SOURCES
      assets/LiberationSans-Bold.ttf
  )
  set_target_properties(bradware_assets PROPERTIES POSITION_INDEPENDENT_CODE ON)

  add_library(bradware_ui INTERFACE)
  add_library(bradware::ui ALIAS bradware_ui)

  target_sources(bradware_ui INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/Typography.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/Primitives.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/Keyboard.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/MIDILearnOverlay.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/PresetBrowser.cpp"
  )
  target_include_directories(bradware_ui INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
  target_compile_features(bradware_ui INTERFACE cxx_std_17)

  target_link_libraries(bradware_ui INTERFACE
    bradware::dsp
    bradware::plugin
    bradware_assets
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_gui_basics
  )
endif()
