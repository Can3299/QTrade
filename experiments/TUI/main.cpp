#include <iostream>
#include <string>
#include <termios.h>
#include <unistd.h>

using namespace std;

// ANSI escape codes
const string CLEAR_LINE = "\033[2K";
const string CLEAR_SCREEN = "\033[2J";
const string CURSOR_HOME = "\033[H";
const string HIDE_CURSOR = "\033[?25l";
const string SHOW_CURSOR = "\033[?25h";
const string SAVE_CURSOR = "\033[s";
const string RESTORE_CURSOR = "\033[u";

string moveCursor(int row, int col) {
    return "\033[" + to_string(row) + ";" + to_string(col) + "H";
}

string moveUp(int lines) { return "\033[" + to_string(lines) + "A"; }
string moveDown(int lines) { return "\033[" + to_string(lines) + "B"; }

void waitForKey() {
    cout << "\nPress ENTER to continue...";
    cin.ignore();
}

// Disable canonical mode to read single key presses
char getKey() {
    termios oldt, newt;
    char ch;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}

void colorTest() {
    cout << CLEAR_SCREEN << CURSOR_HOME;
    cout << "=== COLOR TEST ===\n\n";

    cout << "\033[1mBold Text\033[0m\n";
    cout << "\033[4mUnderlined Text\033[0m\n";
    cout << "\033[7mReversed Colors\033[0m\n\n";

    cout << "Basic foreground colors:\n";
    for (int i = 30; i <= 37; ++i) {
        cout << "\033[" << i << "mColor " << i << "\033[0m  ";
    }

    cout << "\n\nBackground colors:\n";
    for (int i = 40; i <= 47; ++i) {
        cout << "\033[" << i << "m" << "  BG " << i << "  \033[0m  ";
    }

    cout << "\n\n256-color mode (0–15):\n";
    for (int i = 0; i < 16; ++i) {
        cout << "\033[48;5;" << i << "m " << i << " \033[0m ";
    }

    cout << "\n\n";
    waitForKey();
}

// Menu entries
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

const int menuCount = sizeof(menuItems) / sizeof(menuItems[0]);

void drawMenu(int selected) {
    cout << CLEAR_SCREEN << CURSOR_HOME;
    cout << "=== ANSI ESCAPE CODE TESTER ===\n";
    cout << "Use ↑/↓ to navigate, ENTER to select, Q to quit.\n\n";

    for (int i = 0; i < menuCount; ++i) {
        if (i == selected)
            cout << "\033[7m> " << menuItems[i] << "\033[0m\n";
        else
            cout << "  " << menuItems[i] << "\n";
    }
}

int main() {
    int selected = 0;
    bool running = true;

    while (running) {
        drawMenu(selected);
        char key = getKey();

        if (key == '\033') { // escape sequence
            getKey(); // skip '['
            switch (getKey()) {
                case 'A': // Up
                    selected = (selected - 1 + menuCount) % menuCount;
                    break;
                case 'B': // Down
                    selected = (selected + 1) % menuCount;
                    break;
            }
        } else if (key == '\n' || key == '\r') { // ENTER key
            cout << CLEAR_SCREEN << CURSOR_HOME;

            switch (selected) {
                case 0:
                    cout << CLEAR_SCREEN << CURSOR_HOME;
                    cout << "Screen cleared!" << endl;
                    waitForKey();
                    break;
                case 1:
                    cout << moveCursor(10, 10) << "Moved to (10,10)" << endl;
                    waitForKey();
                    break;
                case 2:
                    cout << moveUp(3) << "Moved up 3 lines" << endl;
                    waitForKey();
                    break;
                case 3:
                    cout << moveDown(2) << "Moved down 2 lines" << endl;
                    waitForKey();
                    break;
                case 4:
                    cout << HIDE_CURSOR << "Cursor hidden." << endl;
                    waitForKey();
                    break;
                case 5:
                    cout << SHOW_CURSOR << "Cursor shown." << endl;
                    waitForKey();
                    break;
                case 6:
                    cout << SAVE_CURSOR << "Cursor position saved." << endl;
                    waitForKey();
                    break;
                case 7:
                    cout << RESTORE_CURSOR << "Cursor position restored." << endl;
                    waitForKey();
                    break;
                case 8:
                    cout << CLEAR_LINE << "\rLine cleared!" << endl;
                    waitForKey();
                    break;
                case 9:
                    colorTest();
                    break;
                case 10:
                    running = false;
                    break;
            }
        } else if (key == 'q' || key == 'Q') {
            running = false;
        }
    }

    cout << SHOW_CURSOR;
    cout << CLEAR_SCREEN << CURSOR_HOME;
    cout << "Exiting... Goodbye!\n";
    return 0;
}
