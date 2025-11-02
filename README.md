# QTrade

## Note
If you try to compile the project with `compile.sh`, if you receive 
```cmake
CMake Error at /usr/lib/cmake/Boost-1.89.0/BoostConfig.cmake:141 (find_package):
  Could not find a package configuration file provided by "boost_system"
  (requested version 1.89.0) with any of the following names:

    boost_systemConfig.cmake
    boost_system-config.cmake

  Add the installation prefix of "boost_system" to CMAKE_PREFIX_PATH or set
  "boost_system_DIR" to a directory containing one of the above files.  If
  "boost_system" provides a separate development package or SDK, be sure it
  has been installed.
Call Stack (most recent call first):
  /usr/lib/cmake/Boost-1.89.0/BoostConfig.cmake:262 (boost_find_component)
  CMakeLists.txt:45 (find_package)
```
this error, please add the following to the `CMakeLists.txt` file:
```cmake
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
```
to
```cmake
# Find Librarys
find_package(OpenSSL REQUIRED)  # OpenSSL
find_package(CURL REQUIRED)  # CURL
find_package(Boost REQUIRED COMPONENTS thread)  # Boost (system, thread, asio, beast ssl)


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
    Boost::thread
)
```



If the problem persists, you can open an issue *(this solution is currently a temporary fix)*.