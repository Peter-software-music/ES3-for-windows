# Dependencias com versao fixada por commit, para que toda compilacao use exatamente o mesmo codigo.
include(FetchContent)

set(ES3_JUCE_COMMIT   "ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a")   # JUCE 9.0.7 (AGPLv3)
set(ES3_CATCH2_COMMIT "08092139210881f01a34e60c5f2fd6afa0ea4024")   # Catch2 3.16.1 (BSL-1.0)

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
