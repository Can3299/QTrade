#include <iostream>
#include <cmath>

using namespace std;


int main() {
    double value;
    double step;

    string answer;
    cout << "Please enter Value:" << endl;
    cout << "> ";
    cin >> answer;
    value = stod(answer);

    cout << endl << endl;
    cout << "Result:" << endl;
    cout << floor(value / 1) * 1 << endl;
    cout << floor(value / 0.1) * 0.1 << endl; 
    cout << floor(value / 0.01) * 0.01 << endl; 
    cout << floor(value / 0.001) * 0.001 << endl;
}
