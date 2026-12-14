cmake_minimum_required(VERSION 3.22)
project(TrunkRattler VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: link the C++ runtime statically so the .vst3 runs without the VC++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# macOS: universal binary (Apple Silicon + Intel).
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
endif()

# JUCE downloads automatically. To use a checkout you already have:
#   cmake -B build -DJUCE_DIR=/path/to/JUCE
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.9
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(TR_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TR_FORMATS AU)
endif()

juce_add_plugin(TrunkRattler
    COMPANY_NAME                "LexLongcoding"
    BUNDLE_ID                   com.lexlongcoding.trunkrattler
    PLUGIN_MANUFACTURER_CODE    Lxlc
    PLUGIN_CODE                 Trkr
    FORMATS                     ${TR_FORMATS}
    PRODUCT_NAME                "Trunk Rattler"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE      # set TRUE to auto-install into your plug-in folders
    AU_MAIN_TYPE                kAudioUnitType_Effect
    VST3_CATEGORIES             Fx Distortion)

set(TR_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/Theme.cpp
    Source/ui/CarScene.cpp
    Source/ui/Display.cpp)

target_sources(TrunkRattler PRIVATE ${TR_SOURCES})
target_include_directories(TrunkRattler PRIVATE Source)

# Embedded fonts (SIL Open Font License 1.1, see Resources/Fonts)
juce_add_binary_data(TrFonts SOURCES
    Resources/Fonts/SedgwickAveDisplay-Regular.ttf
    Resources/Fonts/SedgwickAve-Regular.ttf
    Resources/Fonts/Michroma-Regular.ttf
    Resources/Fonts/ShareTechMono-Regular.ttf)
set_target_properties(TrFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(TR_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_compile_definitions(TrunkRattler PUBLIC ${TR_DEFS})

option(TR_HEADLESS_TEST_BUILD "Build without ALSA/JACK and optional X11 extensions (CI/test machines only)" OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND TR_HEADLESS_TEST_BUILD)
    set(TR_HEADLESS_DEFS JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0)
    target_compile_definitions(TrunkRattler PUBLIC ${TR_HEADLESS_DEFS})
endif()

target_link_libraries(TrunkRattler
    PRIVATE juce::juce_audio_utils
            juce::juce_dsp
            TrFonts
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Tests
#   DSP only (no JUCE):  g++ -O2 -std=c++17 -I Source tests/dsp_test.cpp -o dsp_test && ./dsp_test out
#   Plugin + editor:     cmake -B build -DTR_BUILD_TESTS=ON && cmake --build build --target TrunkRattlerTests
#                        then run it with an output folder: it writes the editor screenshots there
# ---------------------------------------------------------------------------
option(TR_BUILD_TESTS "Build the test programs" OFF)
if(TR_BUILD_TESTS)
    add_executable(dsp_test tests/dsp_test.cpp)
    target_include_directories(dsp_test PRIVATE Source)

    juce_add_console_app(TrunkRattlerTests PRODUCT_NAME "TrunkRattlerTests")
    target_sources(TrunkRattlerTests PRIVATE tests/PluginTests.cpp ${TR_SOURCES})
    target_include_directories(TrunkRattlerTests PRIVATE Source)
    target_compile_definitions(TrunkRattlerTests PRIVATE ${TR_DEFS} ${TR_HEADLESS_DEFS})
    target_link_libraries(TrunkRattlerTests PRIVATE juce::juce_audio_utils juce::juce_dsp TrFonts juce::juce_recommended_config_flags)
endif()
