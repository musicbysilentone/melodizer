cmake_minimum_required (VERSION 3.22)

# Universal binary (Apple Silicon + Intel) on macOS. Must be set before project().
if (APPLE)
    set (CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set (CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
endif()

project (MELODIZER VERSION 1.1.1 LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: use a local checkout with -DJUCE_PATH=/path/to/JUCE, otherwise download it.
if (DEFINED JUCE_PATH)
    add_subdirectory (${JUCE_PATH} JUCE)
else()
    include (FetchContent)
    FetchContent_Declare (JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable (JUCE)
endif()

juce_add_plugin (Melodizer
    COMPANY_NAME "silenTone"
    COMPANY_WEBSITE "https://github.com/musicbysilentone"
    BUNDLE_ID "com.silentone.melodizer"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon.png"
    PLUGIN_MANUFACTURER_CODE Slnt
    PLUGIN_CODE Mldz
    FORMATS VST3 Standalone
    PRODUCT_NAME "MELODIZER"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Generator)

juce_generate_juce_header (Melodizer)

target_sources (Melodizer PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Engine/Engine.cpp)

target_include_directories (Melodizer PRIVATE Source)

target_compile_definitions (Melodizer PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Melodizer,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Melodizer,JUCE_VERSION>")

target_link_libraries (Melodizer
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Source files contain UTF-8 text (Czech UI strings, ♭/♯).
if (MSVC)
    target_compile_options (Melodizer PRIVATE /utf-8)
endif()

# Engine unit tests (no JUCE needed)
enable_testing()
add_executable (MelodizerTests tests/EngineTests.cpp Source/Engine/Engine.cpp)
add_test (NAME engine COMMAND MelodizerTests)
if (MSVC)
    target_compile_options (MelodizerTests PRIVATE /utf-8)
endif()

# Developer tool: renders UI screenshots (Linux only, off by default)
option (MELODIZER_SNAPSHOT "Build the UI snapshot tool" OFF)
if (MELODIZER_SNAPSHOT)
    juce_add_console_app (MelodizerSnapshot PRODUCT_NAME "MelodizerSnapshot")
    target_sources (MelodizerSnapshot PRIVATE tools/Snapshot.cpp)
    target_include_directories (MelodizerSnapshot PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/Melodizer_artefacts/JuceLibraryCode Source)
    target_compile_definitions (MelodizerSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries (MelodizerSnapshot PRIVATE Melodizer juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
