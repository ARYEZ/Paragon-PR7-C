cmake_minimum_required(VERSION 3.24)

# macOS: build one universal binary for Apple Silicon and Intel Macs.
# These must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")

project(ParagonPR7C VERSION 0.5.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(PARAGON_BUILD_TESTS "Build the unit tests" ON)

include(cmake/Dependencies.cmake)

juce_add_plugin(ParagonPR7C
    PRODUCT_NAME             "Paragon PR7-C"
    COMPANY_NAME             "Paragon"
    BUNDLE_ID                "com.paragon.paragonpr7c"
    PLUGIN_MANUFACTURER_CODE Prgn     # the same maker as PR7-G, PR7-B and PR7-V
    PLUGIN_CODE              Pr7c     # four characters, exactly one upper case; unique in the family
    FORMATS                  VST3
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    VST3_CATEGORIES          Fx Dynamics EQ
    COPY_PLUGIN_AFTER_BUILD  FALSE
    NEEDS_CURL               TRUE)    # (0.5.1) CHECK FOR UPDATES: HTTPS on Linux through libcurl
                                      # (libcurl4-openssl-dev); Windows uses WinINet, macOS its own

# Inter (SIL Open Font License, see resources/fonts/OFL-LICENSE.txt), built
# into the plugin so it looks the same on every computer.
juce_add_binary_data(ParagonPR7CFonts
    HEADER_NAME ParagonFonts.h
    NAMESPACE   ParagonFonts
    SOURCES
        resources/fonts/Inter-Regular.ttf
        resources/fonts/Inter-SemiBold.ttf
        resources/fonts/InterDisplay-BlackItalic.ttf)

target_sources(ParagonPR7C
    PRIVATE
        source/Parameters.cpp
        source/PluginProcessor.cpp
        source/PluginEditor.cpp
        source/dsp/ChannelEq.cpp
        source/dsp/Compressor.cpp
        source/dsp/Limiter.cpp
        source/dsp/Gate.cpp
        source/dsp/Saturation.cpp
        source/dsp/ConsoleColour.cpp
        source/dsp/StereoTools.cpp
        source/ChannelRegistry.cpp
        source/PresetManager.cpp
        source/UpdateService.cpp
        source/engine/Updates.cpp
        source/FactoryPresets.cpp
        source/ui/MainView.cpp
        source/ui/Controls.cpp
        source/ui/LevelMeter.cpp
        source/ui/Logo.cpp
        source/ui/LedDisplay.cpp
        source/ui/ParagonLookAndFeel.cpp
        source/ui/Finish.cpp
        source/ui/UpdatePanel.cpp)

target_include_directories(ParagonPR7C PUBLIC source)

target_compile_definitions(ParagonPR7C
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(ParagonPR7C
    PRIVATE
        ParagonPR7CFonts
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_warning_flags   # strict warnings for our code only
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

if(PARAGON_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
