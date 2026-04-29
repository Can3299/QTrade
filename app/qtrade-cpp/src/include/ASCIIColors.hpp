#pragma once
#include <string>


enum ScreenTypes {Normal, Alternate};


// Screen Buffers
inline const char* changeScreen(const ScreenTypes type) {
    if (type == ScreenTypes::Normal) {
        return "\033[?1049l";

    } else if (type == ScreenTypes::Alternate) {
        return "\033[?1049h";

    }
}


// Terminal Colors
std::string useColor(int text_color, int background_color = 0, int extra = 0) {
    std::string outputText;

    if (text_color != 0) {
        outputText += "\033[" + std::to_string(text_color) + "m";
    }

    if (background_color != 0) {
        outputText += "\033[" + std::to_string(background_color) + "m";
    }

    if (extra != 0) {
        outputText += "\033[" + std::to_string(extra) + "m";
    }
    
    return outputText;
}

std::string coloredText(std::string text, int text_color, int background_color = 0, int extra = 0) {
    std::string outputText;

    if (text_color != 0) {
        outputText += "\033[" + std::to_string(text_color) + "m";
    }

    if (background_color != 0) {
        outputText += "\033[" + std::to_string(background_color) + "m";
    }

    if (extra != 0) {
        outputText += "\033[" + std::to_string(extra) + "m";
    }
    outputText += text + "\033[0m";

    return outputText;
}

inline const char* finishColor() {
    return "\033[0m";
}


// Cursor
inline const char* cursorHome() {
    return "\033[H";
}

inline const char* showCursor() {
    return "\033[?25h";
}

inline const char* hideCursor() {
    return "\033[?25l";
}

inline const char* saveCursor() {
    return "\033[s";
}

inline const char* restoreCursor() {
    return "\033[u";
}

inline std::string moveCursor(const int& row, const int& col) {
    return "\033[u" + std::to_string(row) + ";" + std::to_string(col) + "H";
}

inline std::string moveUpCursor(const int& lines) {
    return "\033[" + std::to_string(lines) + "A";
}

inline std::string moveDownCursor(const int& lines) {
    return "\033[" + std::to_string(lines) + "B";
}

inline std::string moveRightCursor(const int& characters) {
    return "\033[" + std::to_string(characters) + "C";
}

inline std::string moveLeftCursor(const int& characters) {
    return "\033[" + std::to_string(characters) + "D";
}


// Clear
inline const char* clearScreen() {
    return "\033[2J\033[H";
}

inline const char* clearLine() {
    return "\033[2K";
}