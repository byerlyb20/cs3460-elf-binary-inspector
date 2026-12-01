cmake_minimum_required(VERSION 3.12)
project(ELFBinaryInspector LANGUAGES CXX)
option(ELF_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

add_library(elf_inspector
    src/binary_reader.cpp
    src/file_buffer.cpp
    src/elf_inspector.cpp
    src/elf_printer.cpp
)
target_include_directories(elf_inspector PUBLIC src)
target_compile_features(elf_inspector PUBLIC cxx_std_20)
if(MSVC)
    target_compile_options(elf_inspector PRIVATE /W4)
else()
    target_compile_options(elf_inspector PRIVATE -Wall -Wextra -Wpedantic)
    if(ELF_WARNINGS_AS_ERRORS)
        target_compile_options(elf_inspector PRIVATE -Werror)
    endif()
endif()
add_executable(ELFBinaryInspector src/main.cpp)
target_link_libraries(ELFBinaryInspector PRIVATE elf_inspector)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest CONFIG QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.15.2
            GIT_SHALLOW TRUE
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_executable(elf_unit_tests tests/unit_tests.cpp)
    target_link_libraries(elf_unit_tests PRIVATE elf_inspector GTest::gtest_main)
    target_compile_definitions(elf_unit_tests PRIVATE SAMPLE_ELF_PATH="${CMAKE_SOURCE_DIR}/sample.elf")
    include(GoogleTest)
    gtest_discover_tests(elf_unit_tests)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME integration COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_inspector.py $<TARGET_FILE:ELFBinaryInspector>)
endif()
