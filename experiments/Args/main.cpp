#include <iostream>

using namespace std;

// g++ main.cpp -o main.run


int main(int argc, char* argv[]) {
    for (size_t i = 0; i < argc; i++) {
        cout << "Argument: " << argv[i] << endl;
    }
}
