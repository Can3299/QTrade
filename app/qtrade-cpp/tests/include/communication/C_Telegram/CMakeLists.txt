cmake_minimum_required(VERSION 3.20)
#project(TestTelegramBot VERSION 1.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(TARGET_NAME1 "C_TelegramTest")
set(TARGET_NAME2 "TelegramBot")

if (WIN32)
    set(EXE_SUFFIX ".exe")
else ()
    set(EXE_SUFFIX ".run")
endif ()


# Custop Targets
add_custom_target(clean_exe
    COMMAND ${CMAKE_COMMAND} -E remove ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/*${EXE_SUFFIX}
    COMMENT "The old executable file has been deleted."
)


# Librarys
option(BUILD_DYNAMIC_LIB "Dynamically link libraries" ON)  # Default
option(BUILD_STATIC_LIB "Statically link libraries" OFF)

# Dynamic
if (BUILD_DYNAMIC_LIB)
    set(CURL_USE_STATIC_LIBS ON)

endif()

# Static
if (BUILD_STATIC_LIB)
    set(CURL_USE_STATIC_LIBS OFF)
endif()

# Find Librarys
find_package(CURL REQUIRED)  # CURL


# Executable
add_executable(${TARGET_NAME1}${EXE_SUFFIX} ${TARGET_NAME1}.cpp)
add_executable(${TARGET_NAME2}${EXE_SUFFIX} ${TARGET_NAME2}.cpp)

target_include_directories(${TARGET_NAME1}${EXE_SUFFIX} PRIVATE
    ../../../../src/include
)
target_include_directories(${TARGET_NAME2}${EXE_SUFFIX} PRIVATE
    ../../../../src/include
)
target_link_libraries(${TARGET_NAME1}${EXE_SUFFIX} PRIVATE
    CURL::libcurl
)
target_link_libraries(${TARGET_NAME2}${EXE_SUFFIX} PRIVATE
    CURL::libcurl
)
