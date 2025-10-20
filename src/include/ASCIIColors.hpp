#pragma once
#include <string>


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

inline const char* clearScreen() {
    return "\033[2J\033[H";
}


/*
\033                        Indicates the use of ANSI Escape Codes.
[                           Acts as a starter for style and color codes.
CODE
m                           Indicates the end of the code and tells the terminal to apply the specified style or color.

\033[1m                     Prints bold text.


Basic
=================================
Reset Colors                 0
Bold                         1       
Dim                          2       // May not be supported on all terminals.
Italic                       3       // May not be supported on all terminals.
Underlined(underline)        4
Blinking(blink)              5       // May not be supported on all terminals.
Invert Colors                7       // Swaps the colors of the foreground and background.
Hidden                       8       // Text is not visible.
Strikethrough                9       // May not be supported on all terminals.

Text Colors
=================================
Black                       30
Red                         31
Green                       32
Yellow                      33
Blue                        34
Purple                      35
Cyan                        36
White                       37

Bright Text Colors (Bold)
=================================
Bright Black                90
Bright Red                  91
Bright Green                92
Bright Yellow               93
Bright Blue                 94
Bright Purple               95
Bright Turquoise            96
Bright White                97


Background Colors
=================================
Black                       40
Red                         41
Green                       42
Yellow                      43
Blue                        44
Purple                      45
Cyan                        46
White                       47
Gray                        240

Bright Background Colors (Bold)
=================================
Bright Black                100
Bright Red                  101
Bright Green                102
Bright Yellow               103
Bright Blue                 104
Bright Purple               105
Bright Turquoise            106
Bright White                107
*/
