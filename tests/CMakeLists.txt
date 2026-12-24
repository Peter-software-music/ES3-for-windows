# Cada grupo de testes tambem grava um arquivo JUnit em build/relatorios; o relatorio publicado pelo GitHub e
# montado a partir deles (tools/relatorio.py).
set(ES3_REPORTS "${CMAKE_BINARY_DIR}/relatorios")
file(MAKE_DIRECTORY "${ES3_REPORTS}")
function(es3_add_test name)
    add_test(NAME ${name} COMMAND ${ARGN} --reporter console --reporter "JUnit::out=${ES3_REPORTS}/${name}.xml")
endfunction()

# ---- testes do nucleo (sem JUCE)
add_executable(es3_core_tests
    TestTools.h
    ParameterTests.cpp
    EngineTests.cpp
    VoiceTests.cpp
    OscillatorTests.cpp
    FilterTests.cpp
    EnvelopeLfoTests.cpp
    ModulationTests.cpp
    EffectsTests.cpp
    CharacterTests.cpp
    QualityTests.cpp
    DigiwaveTests.cpp
    MacroTests.cpp
    PresetTests.cpp
    FamilyTests.cpp
    FactoryTests.cpp)
target_link_libraries(es3_core_tests PRIVATE es3_core Catch2::Catch2WithMain)
target_compile_definitions(es3_core_tests PRIVATE 
    ES3_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    ES3_FACTORY_BANK="${PROJECT_SOURCE_DIR}/resources/presets/fabrica.es3bank"
    ES3_FACTORY_BANK_2="${PROJECT_SOURCE_DIR}/resources/presets/fabrica2.es3bank")
es3_apply_flags(es3_core_tests)
es3_add_test(motor es3_core_tests "~[fabrica]")
es3_add_test(presets-de-fabrica es3_core_tests "[fabrica]")

# ---- toca presets e grava WAV (demonstracoes e conferencia de volume)
add_executable(es3_render Render.cpp)
target_link_libraries(es3_render PRIVATE es3_core)
es3_apply_flags(es3_render)

# ---- medicoes do motor: afinacao, aliasing, filtros e uso de processador
add_executable(es3_measure Measure.cpp)
target_link_libraries(es3_measure PRIVATE es3_core)
es3_apply_flags(es3_measure)

# ---- docs/PARAMETROS.md e gerado a partir do codigo; o teste acusa um documento desatualizado
add_executable(es3_parameter_doc ParameterDoc.cpp)
target_link_libraries(es3_parameter_doc PRIVATE es3_core)
es3_apply_flags(es3_parameter_doc)
add_test(NAME documentacao COMMAND es3_parameter_doc --conferir "${PROJECT_SOURCE_DIR}/docs/PARAMETROS.md")

# ---- testes da camada do plugin (processador, estado, parametros no host) e imagens da interface
if(ES3_BUILD_PLUGIN)
    # Usa o codigo ja compilado do plugin: herda apenas os cabecalhos e as definicoes.
    function(es3_add_plugin_tool name)
        juce_add_console_app(${name} PRODUCT_NAME "${name}")
        target_sources(${name} PRIVATE ${ARGN})
        target_include_directories(${name} PRIVATE $<TARGET_PROPERTY:ES3,INCLUDE_DIRECTORIES>)
        target_compile_definitions(${name} PRIVATE $<FILTER:$<TARGET_PROPERTY:ES3,COMPILE_DEFINITIONS>,EXCLUDE,JUCE_STANDALONE_APPLICATION.*>)
        target_link_libraries(${name} PRIVATE ES3 es3_core)
        # A biblioteca do plugin ja define este valor; sem isto o compilador avisa que ele foi redefinido.
        get_target_property(definitions ${name} COMPILE_DEFINITIONS)
        list(FILTER definitions EXCLUDE REGEX "^JUCE_STANDALONE_APPLICATION=1$")
        set_target_properties(${name} PROPERTIES COMPILE_DEFINITIONS "${definitions}")
    endfunction()

    es3_add_plugin_tool(es3_plugin_tests PluginTests.cpp LibraryTests.cpp InterfaceTests.cpp StandaloneTests.cpp PluginTestTools.h FakeAudio.h)
    target_link_libraries(es3_plugin_tests PRIVATE Catch2::Catch2)
    es3_add_test(plugin es3_plugin_tests "~[interface]")
    es3_add_test(interface es3_plugin_tests "[interface]")

    es3_add_plugin_tool(es3_snapshot Snapshot.cpp)

    # Hospedeiro de teste: nao contem o codigo do plugin, apenas carrega o ES3.vst3 pronto.
    juce_add_console_app(es3_host_test PRODUCT_NAME "es3_host_test")
    target_sources(es3_host_test PRIVATE HostTest.cpp)
    target_compile_definitions(es3_host_test PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(es3_host_test PRIVATE es3_core Catch2::Catch2 juce::juce_audio_processors juce::juce_recommended_config_flags)
    if(MSVC)
        target_compile_options(es3_host_test PRIVATE /utf-8 /bigobj)
    endif()
    get_target_property(es3_vst3 ES3_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
    add_dependencies(es3_host_test ES3_VST3)
    es3_add_test(hospedeiro es3_host_test "${es3_vst3}")
endif()
