cmake_minimum_required(VERSION 3.22)

project(SH101Clone VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    # Universal binary for Apple Silicon and Intel. Override with -DCMAKE_OSX_ARCHITECTURES=arm64 for a faster local build.
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()

option(SH101_AUTO_INSTALL "On macOS, copy built VST3/AU bundles into the user plug-in folders after each build" ON)
option(SH101_BUILD_RENDERER "Build the offline DSP render and test harness" ON)

include(FetchContent)

set(SH101_JUCE_SOURCE_DIR "" CACHE PATH "Optional local JUCE 8 source tree. Empty = fetch from GitHub.")
if(SH101_JUCE_SOURCE_DIR)
    add_subdirectory("${SH101_JUCE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/_juce" EXCLUDE_FROM_ALL)
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.18-security
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

set(SH101_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SH101_FORMATS AU)
endif()

juce_add_plugin(SH101Clone
    PRODUCT_NAME "SH-101 Clone"
    COMPANY_NAME "CustomDSP"
    BUNDLE_ID "com.customdsp.sh101clone"
    PLUGIN_MANUFACTURER_CODE Cdsp
    PLUGIN_CODE Sh01
    FORMATS ${SH101_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Instrument Synth"
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    AU_EXPORT_PREFIX Sh01
    VST3_AUTO_MANIFEST FALSE
)

target_sources(SH101Clone PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(SH101Clone PRIVATE Source)

target_compile_definitions(SH101Clone PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_MODAL_LOOPS_PERMITTED=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
)

target_link_libraries(SH101Clone PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
)

# -----------------------------------------------------------------------------
# macOS: copy VST3/AU into the user plug-in folders after every build and let
# CoreAudio re-scan the AU. The installed bundles are complete Mac bundles.
# -----------------------------------------------------------------------------
if(APPLE AND SH101_AUTO_INSTALL)
    add_custom_command(TARGET SH101Clone_VST3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$ENV{HOME}/Library/Audio/Plug-Ins/VST3"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "$<TARGET_BUNDLE_DIR:SH101Clone_VST3>"
            "$ENV{HOME}/Library/Audio/Plug-Ins/VST3/SH-101 Clone.vst3"
        COMMENT "Installing SH-101 Clone.vst3 to ~/Library/Audio/Plug-Ins/VST3"
    )

    if(TARGET SH101Clone_AU)
        add_custom_command(TARGET SH101Clone_AU POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$ENV{HOME}/Library/Audio/Plug-Ins/Components"
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "$<TARGET_BUNDLE_DIR:SH101Clone_AU>"
                "$ENV{HOME}/Library/Audio/Plug-Ins/Components/SH-101 Clone.component"
            COMMAND /bin/sh -c "killall -9 AudioComponentRegistrar 2>/dev/null || true"
            COMMAND /bin/sh -c "pluginkit -m -a -i com.customdsp.sh101clone >/dev/null 2>&1 || true"
            COMMENT "Installing SH-101 Clone.component to ~/Library/Audio/Plug-Ins/Components and refreshing AU registrar"
        )
    endif()
endif()

# -----------------------------------------------------------------------------
# Offline renderer: uses the same DSP engine, writes WAV files for analysis.
# -----------------------------------------------------------------------------
if(SH101_BUILD_RENDERER)
    juce_add_console_app(SH101Render
        PRODUCT_NAME "SH101Render"
    )
    target_sources(SH101Render PRIVATE Tests/RenderHarness.cpp)
    target_include_directories(SH101Render PRIVATE Source)
    target_compile_definitions(SH101Render PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1
    )
    target_link_libraries(SH101Render PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_core
        juce::juce_dsp
        juce::juce_recommended_config_flags
    )
endif()

# -----------------------------------------------------------------------------
# Optional self-test executable (DSP invariants, no audio device).
# -----------------------------------------------------------------------------
juce_add_console_app(SH101SelfTest PRODUCT_NAME "SH101SelfTest")
target_sources(SH101SelfTest PRIVATE Tests/SelfTest.cpp)
target_include_directories(SH101SelfTest PRIVATE Source)
target_compile_definitions(SH101SelfTest PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
)
target_link_libraries(SH101SelfTest PRIVATE
    juce::juce_audio_basics
    juce::juce_core
    juce::juce_dsp
    juce::juce_recommended_config_flags
)

# -----------------------------------------------------------------------------
# Integration smoke test: real AudioProcessor, APVTS, arpeggiator, state, and
# optional editor snapshot (--screenshot).
# -----------------------------------------------------------------------------
juce_add_console_app(SH101PluginSmoke PRODUCT_NAME "SH101PluginSmoke")
target_sources(SH101PluginSmoke PRIVATE Tests/PluginSmoke.cpp)
target_include_directories(SH101PluginSmoke PRIVATE Source)
target_compile_definitions(SH101PluginSmoke PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_MODAL_LOOPS_PERMITTED=1
)
target_link_libraries(SH101PluginSmoke PRIVATE
    SH101Clone
    juce::juce_audio_formats
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
)
