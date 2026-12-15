#pragma once

#include <string>
#include <windows.h>

enum class ConsoleColor : WORD {
    Default = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
    White = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY,
    Blue = FOREGROUND_BLUE,
    LightBlue = FOREGROUND_BLUE | FOREGROUND_INTENSITY,
    Green = FOREGROUND_GREEN | FOREGROUND_INTENSITY,
    Red = FOREGROUND_RED | FOREGROUND_INTENSITY,
    Yellow = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY
};

void SetConsoleSize(int cols, int rows);
void LockConsoleWindowSize();
void ConfigureConsoleWindowButtons();
void DisableConsoleMouseInput();
void SetConsoleCursor(int col, int row);
void SetConsoleCursorVisible(bool visible);
void SetColor(ConsoleColor color);
void DrawCalculatorBanner(int leftCol);
void DrawPanelBox(int startCol, int topRow, int innerWidth, int innerHeight, ConsoleColor borderColor);
void DrawButtonBox(int startCol, int topRow, int innerWidth, const std::string& label, bool active);