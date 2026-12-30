cmake_minimum_required(VERSION 3.22)
# These two must come before project(). They let one build run on Apple silicon and Intel Macs, macOS 12 and later.
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Oldest macOS the plugin runs on")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Mac chips to build for")
project(Plugin VERSION 0.1.3 LANGUAGES C CXX)

# The plugin's name. This is the only place it stands: the window, Logic and the installer all take it from here.
set(PLUGIN_TITLE "EJT 88")
set(PLUGIN_MAKER "Lighthouse Soundz")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
if(APPLE)
  set(FORMATS_WANTED VST3 AU Standalone)
  option(PLUGIN_COPY "Install into ~/Library/Audio/Plug-Ins after each build" TRUE)
else()
  set(FORMATS_WANTED VST3 Standalone)
  set(PLUGIN_COPY FALSE)
endif()
if(PLUGIN_JUCE)   # a JUCE 8.0.10 folder that is already on this computer
  add_subdirectory(${PLUGIN_JUCE} ${CMAKE_BINARY_DIR}/juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()
juce_add_plugin(Plugin
  COMPANY_NAME "${PLUGIN_MAKER}"
  BUNDLE_ID "com.elijahtenta.compressor"
  PLUGIN_MANUFACTURER_CODE Eltn
  PLUGIN_CODE Cmpr
  FORMATS ${FORMATS_WANTED}
  PRODUCT_NAME "${PLUGIN_TITLE}"
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Fx Dynamics
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  COPY_PLUGIN_AFTER_BUILD ${PLUGIN_COPY}
)
file(GLOB ASSET_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.ttf" "${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.jpg")
juce_add_binary_data(PluginAssets SOURCES ${ASSET_FILES})
set_target_properties(PluginAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)
set(PLUGIN_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Screen.cpp Source/Glass.cpp Source/Presets.cpp Source/Compressor.cpp)
target_sources(Plugin PRIVATE ${PLUGIN_SOURCES})
add_compile_definitions(PLUGIN_TITLE="${PLUGIN_TITLE}" PLUGIN_MAKER="${PLUGIN_MAKER}" PLUGIN_VERSION="${PROJECT_VERSION}")
target_compile_definitions(Plugin PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Plugin PRIVATE PluginAssets juce::juce_audio_utils juce::juce_dsp juce::juce_gui_extra PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
juce_generate_juce_header(Plugin)

option(PLUGIN_TESTS "Build the offline tests" OFF)
if(PLUGIN_TESTS)
  foreach(test SoundTests WindowTests PictureTests)
    juce_add_console_app(${test} PRODUCT_NAME ${test})
    juce_generate_juce_header(${test})
    target_sources(${test} PRIVATE Tests/${test}.cpp ${PLUGIN_SOURCES})
    target_include_directories(${test} PRIVATE Source)
    target_compile_definitions(${test} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(${test} PRIVATE PluginAssets juce::juce_audio_utils juce::juce_dsp juce::juce_gui_extra juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
  endforeach()
endif()
