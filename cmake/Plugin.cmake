juce_add_plugin(ES3
    VERSION                  "${PROJECT_VERSION}"
    PRODUCT_NAME             "ES3"
    PLUGIN_NAME              "ES3"
    DESCRIPTION              "Sintetizador de tres osciladores inspirado no ES2 classico"
    COMPANY_NAME             "ES3 Project"
    BUNDLE_ID                "org.es3project.es3"
    PLUGIN_MANUFACTURER_CODE Es3p
    PLUGIN_CODE              Es3s
    FORMATS                  VST3 Standalone
    VST3_CATEGORIES          Instrument Synth
    IS_SYNTH                 TRUE
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD  FALSE
    MICROPHONE_PERMISSION_ENABLED FALSE
    NEEDS_CURL               FALSE
    NEEDS_WEB_BROWSER        FALSE)

target_sources(ES3 PRIVATE
    src/plugin/PluginProcessor.cpp
    src/plugin/PluginProcessor.h
    src/plugin/PluginParameter.h)

target_include_directories(ES3 PUBLIC src)

target_compile_definitions(ES3 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_ASIO=1
    JUCE_WASAPI=1
    JUCE_DIRECTSOUND=1
    JUCE_MODAL_LOOPS_PERMITTED=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

target_link_libraries(ES3
    PRIVATE
        es3_core
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)

if(MSVC)
    target_compile_options(ES3 PUBLIC /utf-8 /MP /bigobj)
endif()
