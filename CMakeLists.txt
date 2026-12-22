cmake_minimum_required(VERSION 3.16)

project(grp_monitor VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(GRP_BUILD_TESTS "Build GoogleTest unit tests" ON)

function(grp_enable_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /utf-8)
        target_compile_definitions(${target_name} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

set(GRP_CORE_SOURCES
    src/util.c
    src/types.c
    src/config.c
    src/classifier.c
    src/source.c
    src/source_sim.c
    src/source_file.c
    src/event.c
    src/observer.c
    src/stats.c
    src/engine.c
    src/report.c
    src/app.c
    src/commands.c
)

add_library(grp_core STATIC ${GRP_CORE_SOURCES})
target_include_directories(grp_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
grp_enable_warnings(grp_core)
if(NOT MSVC)
    target_link_libraries(grp_core PUBLIC m)
endif()

add_executable(grp-monitor src/main.c)
target_link_libraries(grp-monitor PRIVATE grp_core)
grp_enable_warnings(grp-monitor)

if(GRP_BUILD_TESTS)
    enable_testing()
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest/CMakeLists.txt")
        add_subdirectory(third_party/googletest EXCLUDE_FROM_ALL)
    else()
        find_package(GTest QUIET)
        if(NOT GTest_FOUND)
            include(FetchContent)
            FetchContent_Declare(
                googletest
                URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
                DOWNLOAD_EXTRACT_TIMESTAMP TRUE
            )
            set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
            FetchContent_MakeAvailable(googletest)
        endif()
    endif()

    add_executable(grp_tests
        tests/test_config.cpp
        tests/test_classifier.cpp
        tests/test_source.cpp
        tests/test_stats.cpp
        tests/test_engine.cpp
        tests/test_report.cpp
        tests/test_commands.cpp
    )
    target_link_libraries(grp_tests PRIVATE grp_core GTest::gtest_main)
    target_include_directories(grp_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_compile_definitions(grp_tests PRIVATE
        GRP_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )
    grp_enable_warnings(grp_tests)

    include(CTest)
    add_test(NAME grp_tests COMMAND grp_tests)
endif()

find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    add_custom_target(docs
        COMMAND ${DOXYGEN_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Generating Doxygen documentation"
        VERBATIM
    )
endif()

install(TARGETS grp-monitor RUNTIME DESTINATION bin)
