# The panel as a picture, headless (Linux):  cmake -S tools/render -B build-render -DSR_JUCE_DIR=/path/to/JUCE
cmake_minimum_required(VERSION 3.22)
project(SRRender VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(SR_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(SR_JUCE_DIR)
    add_subdirectory(${SR_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()
set(R ${CMAKE_CURRENT_SOURCE_DIR}/../..)
file(STRINGS ${R}/VERSION SR_VERSION LIMIT_COUNT 1)
set(SR_SOURCES ${R}/src/PluginProcessor.cpp ${R}/src/PluginEditor.cpp ${R}/src/Art.cpp ${R}/src/Metal.cpp
    ${R}/dsp/schallraum.c ${R}/dsp/params.c ${R}/dsp/presets.c)
juce_add_binary_data(SRRenderData SOURCES ${R}/fonts/SpaceGrotesk-Medium.ttf ${R}/fonts/SpaceGrotesk-Bold.ttf ${R}/fonts/JetBrainsMono-Bold.ttf ${R}/assets/logo.jpg)
set(SR_DEFS
    JucePlugin_Name="SCHALL&RAUM" JucePlugin_VersionString="${SR_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0
    JUCE_MODAL_LOOPS_PERMITTED=0)

juce_add_console_app(sr_render PRODUCT_NAME "sr_render")
target_sources(sr_render PRIVATE render.cpp ${SR_SOURCES})
target_include_directories(sr_render PRIVATE ${R}/dsp ${R}/src)
target_compile_definitions(sr_render PRIVATE ${SR_DEFS})
target_link_libraries(sr_render PRIVATE SRRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)

# the window's size kept, the state, the presets, nothing on the panel overlapping (ui_test.cpp)
juce_add_console_app(sr_ui_test PRODUCT_NAME "sr_ui_test")
target_sources(sr_ui_test PRIVATE ui_test.cpp ${SR_SOURCES})
target_include_directories(sr_ui_test PRIVATE ${R}/dsp ${R}/src)
target_compile_definitions(sr_ui_test PRIVATE ${SR_DEFS})
target_link_libraries(sr_ui_test PRIVATE SRRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)

# the 30-second teaser: the plugin playing, the camera moving over it (teaser.cpp; frames to stdout for ffmpeg)
juce_add_console_app(sr_teaser PRODUCT_NAME "sr_teaser")
target_sources(sr_teaser PRIVATE teaser.cpp ${SR_SOURCES})
target_include_directories(sr_teaser PRIVATE ${R}/dsp ${R}/src)
target_compile_definitions(sr_teaser PRIVATE ${SR_DEFS})
target_link_libraries(sr_teaser PRIVATE SRRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)
