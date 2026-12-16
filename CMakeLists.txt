cmake_minimum_required(VERSION 3.22)

project(GigabullTuner VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(GIGABULL_TUNER_BUILD_PLUGIN "Build the plugin (downloads JUCE unless JUCE_SOURCE_DIR is set)" ON)
set(JUCE_SOURCE_DIR "" CACHE PATH "A local JUCE checkout. Empty downloads JUCE 8.0.10.")
set(GIGABULL_TUNER_AAX_SDK_PATH "" CACHE PATH "An Avid AAX SDK to use instead of the one JUCE bundles.")

# Pitch detection: plain C++, no JUCE, so the tests build in seconds.
add_library(GigabullTunerDsp STATIC
    source/dsp/Biquad.cpp
    source/dsp/MeterBallistics.cpp
    source/dsp/NoteMath.cpp
    source/dsp/PitchDetector.cpp
    source/dsp/TunerTracker.cpp)
target_include_directories(GigabullTunerDsp PUBLIC source/dsp)
set_target_properties(GigabullTunerDsp PROPERTIES POSITION_INDEPENDENT_CODE ON)

enable_testing()
add_executable(GigabullTunerTests tests/PitchDetectorTests.cpp)
target_link_libraries(GigabullTunerTests PRIVATE GigabullTunerDsp)
add_test(NAME GigabullTunerTests COMMAND GigabullTunerTests)

if(NOT GIGABULL_TUNER_BUILD_PLUGIN)
    return()
endif()

if(JUCE_SOURCE_DIR)
    add_subdirectory("${JUCE_SOURCE_DIR}" JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.10
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# AAX (Pro Tools) builds on macOS and Windows. JUCE 8 bundles the AAX SDK; point
# GIGABULL_TUNER_AAX_SDK_PATH at a newer one from Avid if you need it.
set(GIGABULL_TUNER_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND GIGABULL_TUNER_FORMATS AU AAX)
elseif(WIN32)
    list(APPEND GIGABULL_TUNER_FORMATS AAX)
endif()
if(GIGABULL_TUNER_AAX_SDK_PATH)
    juce_set_aax_sdk_path("${GIGABULL_TUNER_AAX_SDK_PATH}")
endif()

juce_add_plugin(GigabullTuner
    PRODUCT_NAME "Gigabull Tuner"
    COMPANY_NAME "Gigabull"
    COMPANY_WEBSITE "https://gigabull.net"
    BUNDLE_ID net.gigabull.tuner
    PLUGIN_MANUFACTURER_CODE Gbul
    PLUGIN_CODE GbTn
    FORMATS ${GIGABULL_TUNER_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Analyzer Tools
    AU_MAIN_TYPE kAudioUnitType_Effect
    AAX_CATEGORY AAX_ePlugInCategory_None
    ICON_BIG assets/gigabull_icon.png)

juce_add_binary_data(GigabullTunerAssets SOURCES
    assets/GigabullAccent.otf
    assets/fonts/Rajdhani-Bold.ttf
    assets/fonts/Rajdhani-SemiBold.ttf
    assets/fonts/ShareTechMono-Regular.ttf
    assets/gigabull_icon.png
    assets/gigabull_logo.png)

target_sources(GigabullTuner PRIVATE
    source/plugin/AnalysisThread.cpp
    source/plugin/GigabullLookAndFeel.cpp
    source/plugin/PluginEditor.cpp
    source/plugin/PluginProcessor.cpp
    source/plugin/ScanlineOverlay.cpp
    source/plugin/TunerDisplayComponent.cpp)

target_compile_definitions(GigabullTuner PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(GigabullTuner
    PRIVATE
        GigabullTunerAssets
        GigabullTunerDsp
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# A small host that loads the built VST3 and checks it: pass-through, mute, saved state, editor.
option(GIGABULL_TUNER_BUILD_HOST_CHECK "Build the VST3 host check and the editor check" ON)
if(GIGABULL_TUNER_BUILD_HOST_CHECK)
    juce_add_console_app(GigabullTunerHostCheck PRODUCT_NAME "GigabullTunerHostCheck")
    target_sources(GigabullTunerHostCheck PRIVATE tests/PluginHostCheck.cpp)
    target_compile_definitions(GigabullTunerHostCheck PRIVATE
        JUCE_PLUGINHOST_VST3=1
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)
    target_link_libraries(GigabullTunerHostCheck PRIVATE
        juce::juce_audio_processors
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    add_dependencies(GigabullTunerHostCheck GigabullTuner_VST3)
    get_target_property(GIGABULL_TUNER_VST3_PATH GigabullTuner_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
    add_test(NAME GigabullTunerHostCheck COMMAND GigabullTunerHostCheck "${GIGABULL_TUNER_VST3_PATH}")

    # The processor and editor without a host: checks what the editor shows and saves pictures of it.
    juce_add_console_app(GigabullTunerEditorCheck PRODUCT_NAME "GigabullTunerEditorCheck")
    target_sources(GigabullTunerEditorCheck PRIVATE
        tests/EditorCheck.cpp
        source/plugin/AnalysisThread.cpp
        source/plugin/GigabullLookAndFeel.cpp
        source/plugin/PluginEditor.cpp
        source/plugin/PluginProcessor.cpp
        source/plugin/ScanlineOverlay.cpp
        source/plugin/TunerDisplayComponent.cpp)
    target_compile_definitions(GigabullTunerEditorCheck PRIVATE
        JucePlugin_Name="Gigabull Tuner"
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)
    target_link_libraries(GigabullTunerEditorCheck PRIVATE
        GigabullTunerAssets
        GigabullTunerDsp
        juce::juce_audio_utils
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    add_test(NAME GigabullTunerEditorCheck COMMAND GigabullTunerEditorCheck)
endif()
