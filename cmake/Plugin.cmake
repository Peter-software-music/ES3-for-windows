juce_add_plugin(ES3
    VERSION                  "${PROJECT_VERSION}"
    PRODUCT_NAME             "ES3"
    PLUGIN_NAME              "ES3"
    DESCRIPTION              "Sintetizador de tres osciladores inspirado no ES2 classico"
    COMPANY_NAME             "ES3 Project"
    BUNDLE_ID                "org.es3project.es3"
    ICON_BIG                 "${PROJECT_SOURCE_DIR}/resources/icons/es3-512.png"
    ICON_SMALL               "${PROJECT_SOURCE_DIR}/resources/icons/es3-64.png"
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

# Fontes livres e presets de fabrica ficam dentro do proprio plugin: nao ha arquivos soltos para perder.
juce_add_binary_data(ES3Assets
    HEADER_NAME ES3Assets.h
    NAMESPACE   ES3Assets
    SOURCES
        ${PROJECT_SOURCE_DIR}/resources/fonts/SairaCondensed-Medium.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/SairaCondensed-Bold.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/SairaSemiCondensed-Medium.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/ShareTech-Regular.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/Vera.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/VeraBd.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/Inter-Medium.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/Inter-SemiBold.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/FiraSans-Regular.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/FiraSans-Medium.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/K2D-Bold.ttf
        ${PROJECT_SOURCE_DIR}/docs/TERMOS-DE-USO.txt
        ${PROJECT_SOURCE_DIR}/docs/TERMS-OF-USE.txt
        ${PROJECT_SOURCE_DIR}/resources/presets/fabrica.es3bank
        ${PROJECT_SOURCE_DIR}/resources/presets/fabrica2.es3bank)
set_target_properties(ES3Assets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(ES3 PRIVATE
    src/ui/Advanced.cpp
    src/ui/Advanced.h
    src/ui/Background.cpp
    src/ui/Background.h
    src/ui/Changes.cpp
    src/ui/Commands.cpp
    src/ui/Commands.h
    src/ui/Controls.cpp
    src/ui/Controls.h
    src/ui/Dialog.cpp
    src/ui/Dialog.h
    src/ui/Editor.cpp
    src/ui/Editor.h
    src/ui/FilterDisc.cpp
    src/ui/FilterDisc.h
    src/ui/Glyphs.cpp
    src/ui/Glyphs.h
    src/ui/Faces.cpp
    src/ui/Modern.cpp
    src/ui/Faces.h
    src/ui/Header.cpp
    src/ui/Header.h
    src/ui/Help.cpp
    src/ui/Help.h
    src/ui/HelpText.cpp
    src/ui/Layout.h
    src/ui/Look.cpp
    src/ui/Look.h
    src/ui/Panel.cpp
    src/ui/Panel.h
    src/ui/Relief.cpp
    src/ui/Relief.h
    src/ui/Replicas.cpp
    src/ui/Replicas.h
    src/ui/Report.cpp
    src/ui/Report.h
    src/ui/Strip.cpp
    src/ui/Strip.h
    src/ui/Theme.cpp
    src/ui/Theme.h
    src/ui/Tips.cpp
    src/ui/Tips.h
    src/ui/VectorRouter.cpp
    src/ui/VectorRouter.h
    src/ui/Welcome.cpp
    src/ui/Welcome.h
    src/standalone/AudioModes.cpp
    src/standalone/AudioModes.h
    src/standalone/AudioPage.cpp
    src/standalone/AudioPage.h
    src/standalone/Window.cpp
    src/standalone/Window.h
    src/plugin/BankHandover.h
    src/plugin/DigiwaveLibrary.cpp
    src/plugin/DigiwaveLibrary.h
    src/plugin/ImportSource.cpp
    src/plugin/ImportSource.h
    src/plugin/Machine.cpp
    src/plugin/Machine.h
    src/plugin/PluginParameter.h
    src/plugin/PluginProcessor.cpp
    src/plugin/PluginProcessor.h
    src/plugin/PresetManager.cpp
    src/plugin/PresetManager.h
    src/plugin/Settings.cpp
    src/plugin/Settings.h
    src/plugin/Text.h
    src/plugin/UpdateNotice.cpp
    src/plugin/UpdateNotice.h
    src/plugin/UserFolder.cpp
    src/plugin/UserFolder.h)

target_include_directories(ES3 PUBLIC src)

# O programa independente tem a propria janela (src/standalone) no lugar da do JUCE.
target_sources(ES3_Standalone PRIVATE src/standalone/App.cpp)

target_compile_definitions(ES3 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1
    # o ES3 nao abre nem grava arquivos de audio: sem estes formatos o plugin fica menor
    JUCE_USE_FLAC=0
    JUCE_USE_OGGVORBIS=0
    JUCE_USE_OPUS=0
    JUCE_USE_MP3AUDIOFORMAT=0
    JUCE_USE_WINDOWS_MEDIA_FORMAT=0
    JUCE_ASIO=1
    JUCE_WASAPI=1
    JUCE_DIRECTSOUND=1
    JUCE_MODAL_LOOPS_PERMITTED=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

target_link_libraries(ES3
    PRIVATE
        es3_core
        ES3Assets
        es3_freetype
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)

if(MSVC)
    target_compile_options(ES3 PUBLIC /utf-8 /MP /bigobj)
endif()
