cmake_minimum_required(VERSION 3.22)
project(EQDspProj VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


add_subdirectory(JUCE)

juce_add_plugin(EQDspProj
    COMPANY_NAME "BraedanAudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Brdn
    PLUGIN_CODE EqPl
    FORMATS VST3
    PRODUCT_NAME "EQ DSP Project"
)


# Only the files that were working
target_sources(EQDspProj PRIVATE
    src/Plugin/PluginProcessor.cpp
    src/Plugin/PluginEditor.cpp
)

target_compile_definitions(EQDspProj PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST2=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_compile_definitions(EQDspProj_VST3 PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(EQDspProj PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
