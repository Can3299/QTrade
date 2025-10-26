#include <iostream>
#include <cstdio>
#include <termios.h>
#include <unistd.h>

using namespace std;


char getKey() {
    termios oldt, newt;
    char ch;

    // Save User settings
    tcgetattr(STDIN_FILENO, &oldt);

    // New Settings
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    
    ch = getchar();
    
    // Restore User settings
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}

int main() {
    const string menuItems[] = {
    "Clear screen",
    "Move cursor to (10,10)",
    "Move cursor up 3 lines",
    "Move cursor down 2 lines",
    "Hide cursor",
    "Show cursor",
    "Save cursor position",
    "Restore cursor position",
    "Clear current line",
    "Color and style test",
    "Exit"
    };
    constexpr const int menuCount = sizeof(menuItems) / sizeof(menuItems[0]);


    int selectedMenuIndex = 0;
    while (true) {
        cout << "=== ANSI ESCAPE CODE TESTER ===\n";
        cout << "Use ↑/↓ to navigate, ENTER to select, Q to quit.\n\n";

        for (int i = 0; i < menuCount; ++i) {
            if (i == selectedMenuIndex)
                cout << "\033[7m> " << menuItems[i] << "\033[0m\n";
            else
                cout << "  " << menuItems[i] << "\n";
        }

        char key = getKey();

        cout << key << endl;
        if (key == '\033') {  // Escape Sequence
            getKey();  // Skip "["
            switch (getKey()) {
                case 'A':  // Up Arrow
                    selectedMenuIndex = (selectedMenuIndex - 1 + menuCount) % menuCount;
                    break;

                case 'B':  // Up Arrow
                    selectedMenuIndex = (selectedMenuIndex + 1) % menuCount;
                    break;
            }

        } else if (key == '\n' || key == '\r') {
            cout << "Enter" << endl;
        } else if (key == 27 || key == 'q') {
            return 0;
        }
    }
}