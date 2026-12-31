cmake_minimum_required(VERSION 3.22)
project(DreamSynthOS VERSION 0.9.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(CTest)

# Product policy: macOS ships AU only; Windows ships VST3 only.
# Reject stale cache values and explicit mixed-format builds before fetching JUCE.
if(APPLE)
  set(DREAM_SYNTH_FORMATS AU CACHE STRING "Plugin format (macOS: AU only)")
  if(NOT DREAM_SYNTH_FORMATS STREQUAL "AU")
    message(FATAL_ERROR "Dream Synth OS on macOS supports AU only; configure with -DDREAM_SYNTH_FORMATS=AU")
  endif()
else()
  set(DREAM_SYNTH_FORMATS VST3 CACHE STRING "Plugin format")
  if(NOT DREAM_SYNTH_FORMATS STREQUAL "VST3")
    message(FATAL_ERROR "Dream Synth OS outside macOS supports VST3 only")
  endif()
endif()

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
  FORMATS ${DREAM_SYNTH_FORMATS} AU_MAIN_TYPE kAudioUnitType_Effect PRODUCT_NAME "Dream Synth"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE VST3_CATEGORIES Fx)
juce_add_binary_data(DreamVintageFont SOURCES fonts/dream_lcd.ttf assets/sas_logo.svg)
juce_add_binary_data(DreamUsbModules NAMESPACE DreamUsbModules HEADER_NAME DreamUsbModules.h SOURCES
  ../../blackbox/web/modules/dream/bowed-pad.llfx
  ../../blackbox/web/modules/dream/bowed-harmonic.llfx
  ../../blackbox/web/modules/dream/velvet-reed.llfx
  ../../blackbox/web/modules/dream/broken-glass.llfx
  ../../blackbox/web/modules/dream/deep-resonance.llfx
  ../../blackbox/web/modules/dream/vintage-poly.llfx
  ../../blackbox/web/modules/dream/bowed-freeze.llfx
  ../../blackbox/web/modules/dream/bowed-chorus.llfx
  ../../blackbox/web/modules/dream/bowed-delay.llfx
  ../../blackbox/web/modules/dream/bowed-reverb.llfx)
target_sources(Glassynth PRIVATE Plugin.cpp PanelModel.h VintagePanel.h DreamSyncClient.h DreamUsbProtocol.h PresetLatch.h)
target_compile_definitions(Glassynth PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Glassynth PRIVATE DreamVintageFont DreamUsbModules juce::juce_audio_utils juce::juce_recommended_config_flags)
if(BUILD_TESTING)
  add_executable(dream_preset_latch_test test-preset-latch.cpp)
  add_test(NAME dream-preset-latch COMMAND dream_preset_latch_test)
  add_executable(dream_usb_test test-dream-usb.cpp)
  add_test(NAME dream-usb COMMAND dream_usb_test "${CMAKE_CURRENT_SOURCE_DIR}/../../blackbox/web/modules/dream")
  add_executable(dream_logo_test ../../dream-panel/test-dream-logo.c)
  add_test(NAME dream-logo COMMAND dream_logo_test)
  add_executable(dream_panel_test test-panel.cpp)
  add_test(NAME dream-panel COMMAND dream_panel_test)
  add_executable(dream_vintage_test test-vintage.cpp)
  add_test(NAME dream-vintage COMMAND dream_vintage_test)
  # Run independent DSP regression tests on every desktop toolchain.
  foreach(test_name IN ITEMS tone envelope stress extended)
    add_executable(dream_dsp_${test_name} test-bowed-${test_name}.c)
    set_target_properties(dream_dsp_${test_name} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
    if(NOT MSVC)
      target_link_libraries(dream_dsp_${test_name} PRIVATE m)
    endif()
    add_test(NAME dream-dsp-${test_name} COMMAND dream_dsp_${test_name})
  endforeach()
  add_executable(dream_hybrid test-dream-hybrid.c)
  set_target_properties(dream_hybrid PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
  if(NOT MSVC)
    target_link_libraries(dream_hybrid PRIVATE m)
  endif()
  add_test(NAME dream-hybrid COMMAND dream_hybrid)
  # Load the actual installed/unpacked plugin through JUCE's host API.
  if(APPLE AND "AU" IN_LIST DREAM_SYNTH_FORMATS)
    juce_add_console_app(dream_au_smoke PLUGINHOST_AU TRUE)
    target_sources(dream_au_smoke PRIVATE test-vst3-load.cpp)
    target_compile_definitions(dream_au_smoke PRIVATE DREAM_TEST_AU=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(dream_au_smoke PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
    add_test(NAME dream-au-smoke COMMAND dream_au_smoke "AudioUnit:Effects/aufx,GsYn,Glss")
  endif()
  if("VST3" IN_LIST DREAM_SYNTH_FORMATS)
    add_executable(dream_vst3_smoke test-vst3-load.cpp)
    target_compile_definitions(dream_vst3_smoke PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(dream_vst3_smoke PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
  endif()
endif()
