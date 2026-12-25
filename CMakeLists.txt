cmake_minimum_required(VERSION 3.22)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Oldest supported macOS")
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
endif()
project(TECTON VERSION 1.5.0 LANGUAGES C CXX)

option(TECTON_BUILD_PLUGIN "Build VST3 / AU / Standalone (needs JUCE)" ON)
option(TECTON_BUILD_TESTS "Build the automated tests and the offline renderer" ON)
option(TECTON_COPY_AFTER_BUILD "Install the plug-in into the user's plug-in folder after building" OFF)
set(TECTON_JUCE_PATH "" CACHE PATH "Local JUCE 8 folder. Empty: JUCE is downloaded.")
set(TECTON_JUCE_TAG "8.0.10" CACHE STRING "JUCE version to download")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# --- DSP core: plain C++20, no dependencies, no platform code ---------------
add_library(tecton_core STATIC
  Source/Core/Parameters.cpp Source/Core/TectonEngine.cpp
  Source/Physics/ObjectModels.cpp Source/Presets/Preset.cpp Source/Presets/Randomizer.cpp)
target_include_directories(tecton_core PUBLIC Source)
target_compile_features(tecton_core PUBLIC cxx_std_20)
set_target_properties(tecton_core PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden)
if(MSVC)
  target_compile_definitions(tecton_core PUBLIC _USE_MATH_DEFINES NOMINMAX)
  target_compile_options(tecton_core PUBLIC /utf-8 PRIVATE $<$<CONFIG:Release>:/O2>)
else()
  target_compile_options(tecton_core PRIVATE $<$<CONFIG:Release>:-O3>)
endif()

# --- Tests and tools --------------------------------------------------------
if(TECTON_BUILD_TESTS)
  enable_testing()
  add_executable(tecton_tests Tests/tests.cpp)
  target_link_libraries(tecton_tests PRIVATE tecton_core)
  foreach(t parameters tuning decay objects motion voices midi matrix feedback tectonics realtime blocks modulation sequencer randomize presets randomised everyparameter)
    add_test(NAME ${t} COMMAND tecton_tests ${t})
  endforeach()
  add_executable(tecton_render Tools/render.cpp)
  target_link_libraries(tecton_render PRIVATE tecton_core)
endif()

# --- Plug-in ----------------------------------------------------------------
if(TECTON_BUILD_PLUGIN)
  if(TECTON_JUCE_PATH)
    add_subdirectory("${TECTON_JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)
  else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG ${TECTON_JUCE_TAG} GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
  endif()

  set(formats VST3 Standalone)
  if(APPLE)
    list(APPEND formats AU)
  endif()

  juce_add_plugin(TECTON
    PRODUCT_NAME "TECTON"
    COMPANY_NAME "TECTON Audio"
    BUNDLE_ID "com.tectonaudio.tecton"
    PLUGIN_MANUFACTURER_CODE Tctn
    PLUGIN_CODE Tct1
    DESCRIPTION "Kinetic Resonance Instrument"
    FORMATS ${formats}
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    COPY_PLUGIN_AFTER_BUILD ${TECTON_COPY_AFTER_BUILD})

  set(plugin_sources
    Source/PluginProcessor/PluginProcessor.cpp Source/PluginProcessor/PresetManager.cpp
    Source/PluginEditor/PluginEditor.cpp Source/PluginEditor/LookAndFeel.cpp Source/PluginEditor/Controls.cpp
    Source/PluginEditor/Pages/MainPage.cpp Source/PluginEditor/Pages/EnginePage.cpp Source/PluginEditor/Pages/PhysicsPage.cpp Source/PluginEditor/Pages/TectonicsPage.cpp
    Source/PluginEditor/Pages/MatrixPage.cpp Source/PluginEditor/Pages/SequencerPage.cpp Source/PluginEditor/Pages/TablePages.cpp)
  target_sources(TECTON PRIVATE ${plugin_sources})
  target_compile_definitions(TECTON PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_MODAL_LOOPS_PERMITTED=0
    JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
  target_link_libraries(TECTON PRIVATE tecton_core juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

  if(UNIX AND NOT APPLE)
    # A Linux system without these development headers still gets a working plug-in.
    include(CheckIncludeFile)
    check_include_file(alsa/asoundlib.h TECTON_HAVE_ALSA)
    if(NOT TECTON_HAVE_ALSA)
      message(WARNING "ALSA headers are missing: the Standalone build will have no audio device. Install libasound2-dev.")
      target_compile_definitions(TECTON PUBLIC JUCE_ALSA=0)
    endif()
    foreach(x "Xrandr.h:XRANDR:extensions" "Xinerama.h:XINERAMA:extensions" "Xcursor.h:XCURSOR:Xcursor")
      string(REPLACE ":" ";" x ${x})
      list(GET x 0 h)
      list(GET x 1 n)
      list(GET x 2 d)
      find_path(TECTON_X11_${n} "X11/${d}/${h}")
      if(NOT TECTON_X11_${n})
        target_compile_definitions(TECTON PUBLIC JUCE_USE_${n}=0)
      endif()
    endforeach()
  endif()

  if(TECTON_BUILD_TESTS)
    # Loads the real processor and editor, checks state handling, draws every page to a PNG.
    juce_add_console_app(tecton_plugin_test PRODUCT_NAME "tecton_plugin_test")
    target_sources(tecton_plugin_test PRIVATE Tests/plugin_test.cpp)
    # The JUCE modules are already compiled inside TECTON; only headers and settings are needed here.
    target_compile_definitions(tecton_plugin_test PRIVATE $<TARGET_PROPERTY:TECTON,COMPILE_DEFINITIONS>)
    target_include_directories(tecton_plugin_test PRIVATE Source $<TARGET_PROPERTY:TECTON,INCLUDE_DIRECTORIES>)
    target_link_libraries(tecton_plugin_test PRIVATE TECTON tecton_core)
    add_test(NAME plugin COMMAND tecton_plugin_test)
  endif()
endif()
