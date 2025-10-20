#!/bin/bash
set -euo pipefail  # Check the exit codes of the commands


# getopt
OPTIONS=$(getopt -o b: --long build:,staticLib,dynamicLib,defaultLib -- "$@")
# Options
# -b --build <general-build-type(Debug/Release/RelWithDebInfo/MinSizeRel/tests)>
# --staticLib
# --dynamicLib
# --defaultLib

# Check Inputs
if [ $? -ne 0 ]; then
    echo "ERROR  shell: Parameter Error."
    exit 1
fi

# Reorder "getopt" Output
eval set -- "$OPTIONS"


# Parameters
CMAKE_OPTIONS=()

# Options
while true; do
    case "$1" in
        -b | --build)
            echo "INFO  shell: Build type: $2."
            CMAKE_OPTIONS+=("-DCMAKE_BUILD_TYPE=$2")


            shift 2
            ;;
        --staticLib)
            echo "INFO  shell: static library compile selected."
            CMAKE_OPTIONS+=("-DBUILD_DYNAMIC_LIB=OFF")
            CMAKE_OPTIONS+=("-DBUILD_STATIC_LIB=ON")


            shift
            ;;
        --dynamicLib)
            echo "INFO  shell: dynamic library compile selected."
            CMAKE_OPTIONS+=("-DBUILD_DYNAMIC_LIB=ON")
            CMAKE_OPTIONS+=("-DBUILD_STATIC_LIB=OFF")


            shift
            ;;
        --defaultLib)
            echo "INFO  shell: default library compile selected."
            CMAKE_OPTIONS+=("-DBUILD_DYNAMIC_LIB=OFF")
            CMAKE_OPTIONS+=("-DBUILD_STATIC_LIB=OFF")


            shift
            ;;
        --)
            shift
            break
            ;;
        *)
            echo "ERROR  shell: Unknown option."
            exit 1
            ;;
    esac
done

echo "INFO  shell: Extra parameters: $@."
echo "INFO  shell: All parameters have been set, Parameters: \"${CMAKE_OPTIONS[@]}\"."

echo
#read -n 1 -s -r -p "Press Any Key To Build" && echo
echo "================================================"
echo


mkdir -p ./build/
mkdir -p ./bin/data/

cd ./build/
cmake .. "${CMAKE_OPTIONS[@]}"
cmake --build . --target clean_exe
cmake --build . --parallel $(nproc)
cd ..


exit 0
