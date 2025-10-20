cmake_minimum_required(VERSION 3.20)
project(QTrade VERSION 1.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/build/lib)
set(MAIN_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/build)
set(SCRIPTS_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/build/scripts)
set(TESTS_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/build/tests)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${MAIN_OUTPUT_DIRECTORY})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIRECTORY})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIRECTORY})

option(BUILD_ALL "Build ALL code" ON)
option(BUILD_LIBRARY "Build LIBRARY" OFF)
option(BUILD_MAIN "Build MAIN program" OFF)
option(BUILD_SCRIPTS "Build SCRIPTS" OFF)
option(BUILD_TESTS "Build TESTS" off)

option(BUILD_SHARED "Build CODE with shared library" ON)
option(BUILD_STATIC "Build CODE with static library" off)


if (BUILD_ALL)
    message("INFO  cmake: Build type: BUILD_ALL")

    file(GLOB_RECURSE LIBS "src/*.h" "src/*.hpp")
    file(GLOB_RECURSE SOURCES "src/*.cpp")
    file(GLOB_RECURSE SCRIPTS_LIBS "scripts/*.h" "scripts/*.hpp")
    file(GLOB_RECURSE SCRIPTS "scripts/*.cpp")
    file(GLOB_RECURSE TESTS_LIBS "tests/*.h" "tests/*.hpp")
    file(GLOB_RECURSE TESTS "tests/*.cpp")


elseif (BUILD_LIBRARY)
    message("INFO  cmake: Build type: BUILD_LIBRARY")

    file(GLOB_RECURSE LIBS "src/*.h" "src/*.hpp")

    if (BUILD_SHARED)
        add_library(libs SHARED ${LIBS})
    else ()
        add_library(libs STATIC ${LIBS})
    endif()

elseif (BUILD_MAIN)
    message("INFO  cmake: Build type: BUILD_MAIN")

    file(GLOB_RECURSE SOURCES "src/*.cpp")

    add_executable(exec ${SOURCES})

elseif (BUILD_SCRIPTS)
    message("INFO  cmake: Build type: BUILD_SCRIPTS")

    file(GLOB_RECURSE SCRIPTS_LIBS "scripts/*.h" "scripts/*.hpp")
    file(GLOB_RECURSE SCRIPTS "scripts/*.cpp")

    if (BUILD_SHARED)
        add_library(libs SHARED ${SCRIPTS_LIBS})
    else ()
        add_library(libs STATIC ${SCRIPTS_LIBS})
    endif()

    add_executable(exec ${SCRIPTS})

elseif (BUILD_TESTS)
    message("INFO  cmake: Build type: BUILD_TESTS")

    file(GLOB_RECURSE TESTS_LIBS "tests/*.h" "tests/*.hpp")
    file(GLOB_RECURSE TESTS "tests/*.cpp")

    if (BUILD_SHARED)
        add_library(libs SHARED ${TESTS_LIBS})
    else ()
        add_library(libs STATIC ${TESTS_LIBS})
    endif()

    add_executable(exec ${TESTS})
else ()
    message("INFO  cmake: Build type: Could not find")
    return()
endif()

add_subdirectory(src)
add_subdirectory(scripts)
add_subdirectory(tests)
add_subdirectory(experiments)
