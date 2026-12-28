cmake_minimum_required(VERSION 3.22)
project(DreamSynthOS VERSION 0.4.1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(CTest)
option(DREAM_SYNTH_FETCH_JUCE "Fetch pinned JUCE if no installed/local copy" ON)
if(DEFINED JUCE_ROOT)
  add_subdirectory("${JUCE_ROOT}" JUCE)
else()
  find_package(JUCE CONFIG QUIET)
  if(NOT TARGET juce::juce_audio_utils)
    if(NOT DREAM_SYNTH_FETCH_JUCE)
      message(FATAL_ERROR "Specify -DJUCE_ROOT=/path/to/JUCE or enable DREAM_SYNTH_FETCH_JUCE")
    endif()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
      GIT_TAG 8.0.18-security GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
  endif()
endif()

juce_add_plugin(Glassynth COMPANY_NAME "Dream Synth OS"
  BUNDLE_ID org.glassynth.effect PLUGIN_MANUFACTURER_CODE Glss PLUGIN_CODE GsYn
  FORMATS VST3 PRODUCT_NAME "Dream Synth"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE VST3_CATEGORIES Fx)
target_sources(Glassynth PRIVATE Plugin.cpp PanelModel.h)
target_compile_definitions(Glassynth PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Glassynth PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
if(BUILD_TESTING)
  add_executable(dream_panel_test test-panel.cpp)
  add_test(NAME dream-panel COMMAND dream_panel_test)
  # Load the real packaged VST3 through JUCE's host API; no linked DSP shortcuts.
  add_executable(dream_vst3_smoke test-vst3-load.cpp)
  target_compile_definitions(dream_vst3_smoke PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(dream_vst3_smoke PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
