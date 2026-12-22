# Dependencias com versao fixada por commit, para que toda compilacao use exatamente o mesmo codigo.
include(FetchContent)

set(ES3_JUCE_COMMIT   "ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a")   # JUCE 9.0.7 (AGPLv3)
set(ES3_CATCH2_COMMIT "08092139210881f01a34e60c5f2fd6afa0ea4024")   # Catch2 3.16.1 (BSL-1.0)
set(ES3_FREETYPE_COMMIT "42608f77f20749dd6ddc9e0536788eaad70ea4b5") # FreeType 2.13.3 (FreeType License)

macro(es3_provide_juce)
    if(ES3_JUCE_PATH)
        message(STATUS "ES3: usando o JUCE de ${ES3_JUCE_PATH}")
        add_subdirectory("${ES3_JUCE_PATH}" "${CMAKE_BINARY_DIR}/_juce" EXCLUDE_FROM_ALL)
    else()
        message(STATUS "ES3: baixando o JUCE ${ES3_JUCE_COMMIT}")
        FetchContent_Declare(juce
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG        ${ES3_JUCE_COMMIT}
            GIT_PROGRESS   TRUE)
        FetchContent_MakeAvailable(juce)
    endif()
endmacro()

macro(es3_provide_catch2)
    if(ES3_CATCH2_PATH)
        message(STATUS "ES3: usando o Catch2 de ${ES3_CATCH2_PATH}")
        add_subdirectory("${ES3_CATCH2_PATH}" "${CMAKE_BINARY_DIR}/_catch2" EXCLUDE_FROM_ALL)
        list(APPEND CMAKE_MODULE_PATH "${ES3_CATCH2_PATH}/extras")
    else()
        message(STATUS "ES3: baixando o Catch2 ${ES3_CATCH2_COMMIT}")
        FetchContent_Declare(Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG        ${ES3_CATCH2_COMMIT})
        FetchContent_MakeAvailable(Catch2)
        list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
    endif()
endmacro()

# FreeType: ajusta as letras do painel ao pixel da tela. No Linux o JUCE ja usa a copia do sistema, e duas copias no
# mesmo programa entrariam em conflito; nos demais sistemas entram apenas as partes necessarias, sem dependencias.
macro(es3_provide_freetype)
    add_library(es3_freetype INTERFACE)
    if(UNIX AND NOT APPLE AND NOT ES3_FREETYPE_PATH)
        find_package(Freetype REQUIRED)
        target_link_libraries(es3_freetype INTERFACE Freetype::Freetype)
    else()
        if(ES3_FREETYPE_PATH)
            message(STATUS "ES3: usando o FreeType de ${ES3_FREETYPE_PATH}")
            set(es3_ft "${ES3_FREETYPE_PATH}")
        else()
            message(STATUS "ES3: baixando o FreeType ${ES3_FREETYPE_COMMIT}")
            FetchContent_Declare(freetype
                GIT_REPOSITORY https://github.com/freetype/freetype.git
                GIT_TAG        ${ES3_FREETYPE_COMMIT}
                SOURCE_SUBDIR  sem-cmake)          # so o codigo: a lista de arquivos esta aqui embaixo
            FetchContent_MakeAvailable(freetype)
            set(es3_ft "${freetype_SOURCE_DIR}")
        endif()
        add_library(es3_freetype_code STATIC
            ${es3_ft}/src/base/ftsystem.c
            ${es3_ft}/src/base/ftinit.c
            ${es3_ft}/src/base/ftdebug.c
            ${es3_ft}/src/base/ftbase.c
            ${es3_ft}/src/base/ftbitmap.c
            ${es3_ft}/src/base/ftmm.c
            ${es3_ft}/src/gzip/ftgzip.c
            ${es3_ft}/src/autofit/autofit.c
            ${es3_ft}/src/psnames/psnames.c
            ${es3_ft}/src/sfnt/sfnt.c
            ${es3_ft}/src/truetype/truetype.c)
        target_include_directories(es3_freetype_code BEFORE PUBLIC ${PROJECT_SOURCE_DIR}/src/ui/freetype ${es3_ft}/include)
        target_compile_definitions(es3_freetype_code PRIVATE FT2_BUILD_LIBRARY)
        set_target_properties(es3_freetype_code PROPERTIES C_VISIBILITY_PRESET hidden POSITION_INDEPENDENT_CODE ON)
        target_link_libraries(es3_freetype INTERFACE es3_freetype_code)
    endif()
endmacro()
