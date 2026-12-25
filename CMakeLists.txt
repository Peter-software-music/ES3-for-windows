cmake_minimum_required(VERSION 3.22)

# Runtime do Visual C++ ligado estaticamente: o usuario nao precisa instalar o "Visual C++ Redistributable".
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "" FORCE)

project(ES3 VERSION 1.5.6 DESCRIPTION "Sintetizador inspirado no ES2 classico" LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set_property(GLOBAL PROPERTY USE_FOLDERS YES)

option(ES3_BUILD_PLUGIN "Compila o VST3 e o programa standalone (exige o JUCE)" ON)
option(ES3_BUILD_TESTS  "Compila os testes automatizados e as ferramentas"       ON)
option(ES3_WERROR       "Trata avisos do codigo do ES3 como erros"               OFF)
set(ES3_JUCE_PATH   "" CACHE PATH "Pasta com o JUCE (vazio = baixa a versao fixada)")
set(ES3_CATCH2_PATH "" CACHE PATH "Pasta com o Catch2 (vazio = baixa a versao fixada)")
set(ES3_FREETYPE_PATH "" CACHE PATH "Pasta com o FreeType (vazio = baixa a versao fixada; no Linux, usa a do sistema)")

include(cmake/Dependencies.cmake)
include(cmake/CompilerFlags.cmake)

# ------------------------------------------------------------------ nucleo: motor, parametros e presets (sem JUCE)
add_library(es3_core STATIC
    src/params/Parameters.cpp
    src/params/Language.h
    src/params/Macros.cpp
    src/params/Macros.h
    src/params/Parameters.h
    src/dsp/BandLimited.cpp
    src/dsp/BandLimited.h
    src/dsp/BasicWaves.cpp
    src/dsp/BasicWaves.h
    src/dsp/DigiwaveImport.cpp
    src/dsp/DigiwaveImport.h
    src/dsp/Digiwaves.cpp
    src/dsp/Digiwaves.h
    src/presets/Es2Import.cpp
    src/presets/Es2Import.h
    src/presets/Family.cpp
    src/presets/Family.h
    src/presets/Preset.cpp
    src/presets/Preset.h
    src/presets/PstReader.cpp
    src/presets/PstReader.h
    src/presets/Randomise.cpp
    src/presets/Randomise.h
    src/dsp/Effects.cpp
    src/dsp/Effects.h
    src/dsp/Engine.cpp
    src/dsp/Engine.h
    src/dsp/Envelopes.h
    src/dsp/Filters.cpp
    src/dsp/Filters.h
    src/dsp/Halfband.h
    src/dsp/Simd.h
    src/dsp/Lfo.h
    src/dsp/MathUtils.h
    src/dsp/Oscillators.cpp
    src/dsp/Oscillators.h
    src/dsp/VectorEnvelope.h
    src/dsp/Voice.cpp
    src/dsp/Voice.h)
target_include_directories(es3_core PUBLIC src)
es3_apply_flags(es3_core)

# ------------------------------------------------------------------ plugin e programa standalone
if(ES3_BUILD_PLUGIN)
    es3_provide_juce()
    es3_provide_freetype()
    include(cmake/Plugin.cmake)
endif()

# ------------------------------------------------------------------ testes e ferramentas
if(ES3_BUILD_TESTS)
    enable_testing()
    es3_provide_catch2()
    add_subdirectory(tests)
endif()
