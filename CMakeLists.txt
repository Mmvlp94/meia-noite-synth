cmake_minimum_required(VERSION 3.22)
project(MeiaNoiteSynth VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: embute o runtime do Visual C++ no plugin (nao exige instalar nada no PC)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE: baixado automaticamente (ou pasta local, se JUCE_LOCAL_DIR for informado)
if(DEFINED JUCE_LOCAL_DIR)
    add_subdirectory(${JUCE_LOCAL_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(MNKitData
    NAMESPACE MNKitBinary
    HEADER_NAME MNKitBinary.h
    SOURCES
        MNKit/Fonts/BebasNeue-Regular.ttf
        MNKit/Fonts/Inter-Regular.ttf
        MNKit/Fonts/Inter-SemiBold.ttf)

juce_add_plugin(MeiaNoiteSynth
    COMPANY_NAME "Meia Noite Producoes"
    COMPANY_WEBSITE "https://www.meianoiteproducoes.com"
    PLUGIN_MANUFACTURER_CODE Mnpd
    PLUGIN_CODE Mns1
    FORMATS VST3
    PRODUCT_NAME "Meia Noite Synth"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth)

juce_generate_juce_header(MeiaNoiteSynth)

target_sources(MeiaNoiteSynth PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(MeiaNoiteSynth PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(MSVC)
    target_compile_options(MeiaNoiteSynth PRIVATE /utf-8)
endif()

target_link_libraries(MeiaNoiteSynth
    PRIVATE
        MNKitData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
