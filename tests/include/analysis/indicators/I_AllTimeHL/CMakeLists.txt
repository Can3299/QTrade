cmake_minimum_required(VERSION 3.20)
#project(TestI_AllTimeHL VERSION 1.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(TARGET_NAME "I_AllTimeHLTest")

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
    set(OPENSSL_USE_STATIC_LIBS TRUE)
    set(CURL_USE_STATIC_LIBS ON)
    set(Boost_USE_STATIC_LIBS ON)

endif()

# Static
if (BUILD_STATIC_LIB)
    set(OPENSSL_USE_STATIC_LIBS FALSE)
    set(CURL_USE_STATIC_LIBS OFF)
    set(Boost_USE_STATIC_LIBS OFF)
endif()

# Find Librarys
find_package(OpenSSL REQUIRED)  # OpenSSL
find_package(CURL REQUIRED)  # CURL
find_package(Boost REQUIRED CONFIG COMPONENTS system thread)  # Boost (system, thread, asio, beast ssl)


# Executable
add_executable(${TARGET_NAME}${EXE_SUFFIX} ${TARGET_NAME}.cpp)

target_include_directories(${TARGET_NAME}${EXE_SUFFIX} PRIVATE
    ../../../../../src/include
    ${Boost_INCLUDE_DIRS}
)
target_link_libraries(${TARGET_NAME}${EXE_SUFFIX} PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    CURL::libcurl
    Boost::system
    Boost::thread
)
