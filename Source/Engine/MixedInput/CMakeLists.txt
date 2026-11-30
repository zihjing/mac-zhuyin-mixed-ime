cmake_minimum_required(VERSION 3.12)
project(MixedInput)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# This directory can be built on its own, which is how the mixed-input logic
# is developed and tested on platforms where the rest of the engine does not
# build (the language model code needs POSIX mmap). For example:
#
#   cmake -S Source/Engine/MixedInput -B build-mixed-input -G Ninja
#   cmake --build build-mixed-input
#   ctest --test-dir build-mixed-input --output-on-failure
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    option(ENABLE_TEST "Build Test" On)

    if (MINGW)
        # So that the test executables run without the MinGW runtime DLLs
        # being on the PATH.
        add_link_options(-static)
    endif ()

    if (ENABLE_TEST)
        enable_testing()
        if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.24.0")
            cmake_policy(SET CMP0135 NEW)
        endif ()

        if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.23.0")
            find_package(GTest)
        endif ()

        if (NOT GTest_FOUND)
            set(GTEST_VERSION "v1.17.0")
            MESSAGE(STATUS "Fetching GoogleTest ${GTEST_VERSION} from GitHub")
            include(FetchContent)
            FetchContent_Declare(
                    googletest
                    URL "https://github.com/google/googletest/archive/refs/tags/${GTEST_VERSION}.zip"
            )
            set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
            FetchContent_MakeAvailable(googletest)
        endif ()
    endif ()

    add_subdirectory(../Mandarin ${CMAKE_CURRENT_BINARY_DIR}/Mandarin)
    add_subdirectory(../gramambular2 ${CMAKE_CURRENT_BINARY_DIR}/gramambular2)
endif ()

add_library(MixedInputLib
        EnglishLexicon.h
        EnglishLexicon.cpp
        EnglishTextLanguageModel.h
        MixedInputBuffer.h
        MixedInputBuffer.cpp)
target_include_directories(MixedInputLib PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../Mandarin
        ${CMAKE_CURRENT_SOURCE_DIR}/../gramambular2)
target_link_libraries(MixedInputLib MandarinLib)

if (ENABLE_CLANG_TIDY)
    set_target_properties(MixedInputLib PROPERTIES CXX_CLANG_TIDY "${CLANG_TIDY_COMMAND}")
endif ()

# A command line tool for trying the rules out. See MixedInputTool.cpp.
add_executable(MixedInputTool MixedInputTool.cpp MixedInputTestSupport.h)
target_link_libraries(MixedInputTool MixedInputLib)

if (ENABLE_TEST)
    enable_testing()
    if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.24.0")
        cmake_policy(SET CMP0135 NEW)
    endif ()

    add_executable(MixedInputTest
            EnglishLexiconTest.cpp
            EnglishTextLanguageModelTest.cpp
            MixedInputBufferTest.cpp
            MixedInputTestSupport.h)
    target_compile_definitions(MixedInputTest PRIVATE
            MIXED_INPUT_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
    target_link_libraries(MixedInputTest GTest::gtest_main MixedInputLib gramambular2_lib)
    include(GoogleTest)
    gtest_discover_tests(MixedInputTest)

    add_custom_target(
            runMixedInputTest
            COMMAND ${CMAKE_CURRENT_BINARY_DIR}/MixedInputTest
    )
    add_dependencies(runMixedInputTest MixedInputTest)
endif ()
