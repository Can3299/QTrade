#!/bin/bash
set -euo pipefail  # Check the exit codes of the commands


# getopt
OPTIONS=$(getopt -o b:s --long build:,static -- "$@")
# Options
# -b --build <build-type(all/library/main/scripts/tests)>
# -s --static

# Check Inputs
if [ $? -ne 0 ]; then
    echo "ERROR  shell: Parameter Esrror"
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
            echo "INFO  shell: Build type: $2"
            if [[ "$2" = "all" || "$2" = "a" ]]; then
                # all
                CMAKE_OPTIONS+=("-DBUILD_ALL=ON")

            elif [[ "$2" = "library" || "$2" = "l" ]]; then
                # library
                CMAKE_OPTIONS+=("-DBUILD_ALL=OFF")
                CMAKE_OPTIONS+=("BUILD_LIBRARY=ON")

            elif [[ "$2" = "main" || "$2" = "m" ]]; then
                # main
                CMAKE_OPTIONS+=("-DBUILD_ALL=OFF")
                CMAKE_OPTIONS+=("BUILD_MAIN=ON")

            elif [[ "$2" = "scripts" || "$2" = "s" ]]; then
                # scripts
                CMAKE_OPTIONS+=("-DBUILD_ALL=OFF")
                CMAKE_OPTIONS+=("BUILD_SCRIPTS=ON")

            elif [[ "$2" = "tests" || "$2" = "t" ]]; then
                # tests
                CMAKE_OPTIONS+=("-DBUILD_ALL=OFF")
                CMAKE_OPTIONS+=("BUILD_TESTS=ON")

            else
                echo "ERROR  shell: Unknown build option"
                exit 1
            fi
            shift 2
            ;;
        -s | --static)
            echo "INFO  shell: static compile selected"
            CMAKE_OPTIONS+=("BUILD_SHARED=OFF")
            CMAKE_OPTIONS+=("BUILD_STATIC=ON")
            shift
            ;;
        --)
            shift
            break
            ;;
        *)
            echo "ERROR  shell: Unknown option"
            exit 1
            ;;
    esac
done

echo "INFO  shell: Extra parameters: $@"
echo "INFO  shell: All parameters have been set, Parameters: \"${CMAKE_OPTIONS[@]}\""

echo
read -n 1 -s -r -p "Press Any Key To Build" && echo
echo "================================================"
echo && echo && echo


mkdir -p ./build/
cd ./build/

cmake .. "${CMAKE_OPTIONS[@]}"
cmake --build . --parallel $(nproc)

cd ..
