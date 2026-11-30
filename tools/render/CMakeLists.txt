# V0LN4 without a DAW (Linux, headless):  cmake -S tools/render -B build-render -DV0_JUCE_DIR=/path/to/JUCE
#   v0_render <folder>   techno and a soft pad played into it: stills of every module and a film's frames
#   v0_test              the window's size kept, MIDI learn, the inputs, the state
cmake_minimum_required(VERSION 3.22)
project(V0Render VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(V0_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(V0_JUCE_DIR)
    add_subdirectory(${V0_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()
set(R ${CMAKE_CURRENT_SOURCE_DIR}/../..)
file(STRINGS ${R}/VERSION V0_VERSION LIMIT_COUNT 1)
juce_add_binary_data(V0RenderData SOURCES ${R}/fonts/AnonymousPro-Bold.ttf ${R}/fonts/FiraSans-Bold.ttf)
set(V0_SRC ${R}/swtd-remote/SwtdRemote.cpp ${R}/src/PluginProcessor.cpp ${R}/src/PluginEditor.cpp ${R}/src/Paper.cpp ${R}/src/Modules.cpp ${CMAKE_CURRENT_SOURCE_DIR}/signals.h)
set(V0_DEFS
    JucePlugin_Name="V0LN4" JucePlugin_VersionString="${V0_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=1 V0_USE_GL=0
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0 JUCE_MODAL_LOOPS_PERMITTED=0)

foreach(t v0_render v0_test)
    juce_add_console_app(${t} PRODUCT_NAME "${t}")
    target_include_directories(${t} PRIVATE ${R}/src ${R}/swtd-remote)
    target_compile_definitions(${t} PRIVATE ${V0_DEFS})
    target_link_libraries(${t} PRIVATE V0RenderData juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endforeach()
target_sources(v0_render PRIVATE render.cpp ${V0_SRC})
target_sources(v0_test PRIVATE test.cpp ${V0_SRC})
