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
    PresetTests.cpp)
target_link_libraries(es3_core_tests PRIVATE es3_core Catch2::Catch2WithMain)
target_compile_definitions(es3_core_tests PRIVATE ES3_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
es3_apply_flags(es3_core_tests)
add_test(NAME core COMMAND es3_core_tests)

# ---- testes da camada do plugin (processador, estado, parametros no host)
if(ES3_BUILD_PLUGIN)
    juce_add_console_app(es3_plugin_tests PRODUCT_NAME "es3_plugin_tests")
    target_sources(es3_plugin_tests PRIVATE PluginTests.cpp)
    # Usa o codigo ja compilado do plugin: herda apenas os cabecalhos e as definicoes.
    target_include_directories(es3_plugin_tests PRIVATE $<TARGET_PROPERTY:ES3,INCLUDE_DIRECTORIES>)
    target_compile_definitions(es3_plugin_tests PRIVATE $<FILTER:$<TARGET_PROPERTY:ES3,COMPILE_DEFINITIONS>,EXCLUDE,JUCE_STANDALONE_APPLICATION.*>)
    target_link_libraries(es3_plugin_tests PRIVATE ES3 es3_core Catch2::Catch2)
    add_test(NAME plugin COMMAND es3_plugin_tests)
endif()
