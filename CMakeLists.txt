# V0LN4 - an oscilloscope as a visual (SWTD AUDIO): the plugin (VST3; AU on the Mac; LV2 on Linux) and the standalone
# app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DV0_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: build the MSVC runtime into the plugin (no MSVCP140.dll needed). Must be set before project(),
# and MSVC is not known yet there, so check WIN32. Otherwise hosts with an older runtime DLL fail to scan it.
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

file(STRINGS VERSION V0_VERSION LIMIT_COUNT 1)
project(V0LN4 VERSION ${V0_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(V0_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
set(V0_FORMATS "" CACHE STRING "the formats (empty: VST3 and Standalone; AU on the Mac, LV2 on Linux)")
if(V0_JUCE_DIR)
    add_subdirectory(${V0_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

if(V0_FORMATS)
    set(FORMATS ${V0_FORMATS})
else()
    set(FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND FORMATS AU)
    elseif(UNIX)
        list(APPEND FORMATS LV2)
    endif()
endif()

juce_add_plugin(V0LN4
    PRODUCT_NAME "V0LN4"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.v0ln4"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE V0n4
    FORMATS ${FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Analyzer
    AU_MAIN_TYPE kAudioUnitType_Effect
    LV2URI "https://github.com/swtdr34mz-afk/V0LN4"
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "V0LN4 draws the sound coming in: your audio interface's inputs.")

juce_add_binary_data(V0Data SOURCES
    fonts/AnonymousPro-Bold.ttf
    fonts/FiraSans-Bold.ttf)

set(V0_SOURCES
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/Paper.cpp
    src/Modules.cpp
    swtd-remote/SwtdRemote.cpp)
target_sources(V0LN4 PRIVATE ${V0_SOURCES})
target_include_directories(V0LN4 PRIVATE src swtd-remote)
if(MSVC)
    target_compile_options(V0LN4 PRIVATE /utf-8)   # the Cyrillic on the drawing is UTF-8 in the source
endif()

# OpenGL off everywhere (0.2.1): an OpenGL context in a plugin window crashed Ableton Live; the software renderer
# draws the same picture. (V0_USE_GL=1 still builds the OpenGL version, for testing.)
set(V0_GL 0)
target_compile_definitions(V0LN4 PUBLIC
    V0_USE_GL=${V0_GL}
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(V0LN4
    PRIVATE
        V0Data
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_opengl
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
