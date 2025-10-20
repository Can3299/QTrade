mkdir -p ./build/
mkdir -p ./bin/data/

cd ./build/
cmake ..
cmake --build . --target clean_exe
cmake --build . --parallel $(nproc)
cd ..
