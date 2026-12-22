include(Catch)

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
    PresetTests.cpp
    FactoryTests.cpp)
target_link_libraries(es3_core_tests PRIVATE es3_core Catch2::Catch2WithMain)
target_compile_definitions(es3_core_tests PRIVATE 
    ES3_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    ES3_FACTORY_BANK="${PROJECT_SOURCE_DIR}/resources/presets/fabrica.es3bank")
es3_apply_flags(es3_core_tests)
add_test(NAME core COMMAND es3_core_tests)

# ---- toca presets e grava WAV (demonstracoes e conferencia de volume)
add_executable(es3_render Render.cpp)
target_link_libraries(es3_render PRIVATE es3_core)
es3_apply_flags(es3_render)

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

    es3_add_plugin_tool(es3_plugin_tests PluginTests.cpp InterfaceTests.cpp)
    target_link_libraries(es3_plugin_tests PRIVATE Catch2::Catch2)
    add_test(NAME plugin COMMAND es3_plugin_tests)

    es3_add_plugin_tool(es3_snapshot Snapshot.cpp)
endif()
