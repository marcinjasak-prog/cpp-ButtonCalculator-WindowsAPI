#include "ConsoleUI.hpp"

#include <iostream>

namespace {

    int Utf8DisplayWidth(const std::string& s) {
        int width = 0;
        for (unsigned char c : s) {
            if ((c & 0xC0) != 0x80) {
                ++width;
            }
        }
        return width;
    }

} // namespace

void SetConsoleSize(int cols, int rows) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;

    SMALL_RECT tinyRect = { 0, 0, 1, 1 };
    SetConsoleWindowInfo(hOut, TRUE, &tinyRect);

    COORD bufferSize;
    bufferSize.X = static_cast<SHORT>(cols);
    bufferSize.Y = static_cast<SHORT>(rows);
    if (!SetConsoleScreenBufferSize(hOut, bufferSize)) return;

    SMALL_RECT windowRect;
    windowRect.Left = 0;
    windowRect.Top = 0;
    windowRect.Right = static_cast<SHORT>(cols - 1);
    windowRect.Bottom = static_cast<SHORT>(rows - 1);
    SetConsoleWindowInfo(hOut, TRUE, &windowRect);
}

void LockConsoleWindowSize() {
    HWND hwnd = GetConsoleWindow();
    if (!hwnd) return;

    LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
    style &= ~WS_SIZEBOX;
    SetWindowLongPtr(hwnd, GWL_STYLE, style);

    HMENU hMenu = GetSystemMenu(hwnd, FALSE);
    if (hMenu) {
        EnableMenuItem(hMenu, SC_SIZE, MF_BYCOMMAND | MF_GRAYED);
    }

    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

void ConfigureConsoleWindowButtons() {
    HWND hwnd = GetConsoleWindow();
    if (!hwnd) return;

    LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
    style &= ~(WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    SetWindowLongPtr(hwnd, GWL_STYLE, style);

    HMENU hMenu = GetSystemMenu(hwnd, FALSE);
    if (hMenu) {
        EnableMenuItem(hMenu, SC_CLOSE, MF_BYCOMMAND | MF_GRAYED);
    }

    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

void DisableConsoleMouseInput() {
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    if (hIn == INVALID_HANDLE_VALUE) return;

    DWORD mode = 0;
    if (!GetConsoleMode(hIn, &mode)) return;

    mode &= ~ENABLE_QUICK_EDIT_MODE;
    mode &= ~ENABLE_MOUSE_INPUT;
    mode |= ENABLE_EXTENDED_FLAGS;

    SetConsoleMode(hIn, mode);
}

void SetConsoleCursor(int col, int row) {
    COORD coord;
    coord.X = static_cast<SHORT>(col);
    coord.Y = static_cast<SHORT>(row);
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void SetConsoleCursorVisible(bool visible) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;

    CONSOLE_CURSOR_INFO cursorInfo;
    if (!GetConsoleCursorInfo(hOut, &cursorInfo)) return;

    cursorInfo.bVisible = visible ? TRUE : FALSE;
    SetConsoleCursorInfo(hOut, &cursorInfo);
}

void SetColor(ConsoleColor color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), static_cast<WORD>(color));
}

// 69 columns wide to align cleanly with the outer right edge of the white frames
void DrawCalculatorBanner(int leftCol) {
    static const char* const lines[] = {
        "  CCCC           ll                  ll             tt               ",
        " CC  CC   aa aa  ll     cccc  uu  uu ll     aa aa  tttt    oooo   rrrr",
        " CC      aa  aa  ll    cc     uu  uu ll    aa  aa   tt    oo  oo  rr ",
        " CC  CC  aa  aa  ll    cc     uu  uu ll    aa  aa   tt    oo  oo  rr ",
        "  CCCC    aa aaa llll   cccc   uuuu  llll   aa aaa  ttt    oooo   rr "
    };

    SetColor(ConsoleColor::Green);
    for (int i = 0; i < 5; ++i) {
        SetConsoleCursor(leftCol, 1 + i);
        std::cout << lines[i];
    }
    SetColor(ConsoleColor::Default);
}

void DrawPanelBox(int startCol, int topRow, int innerWidth, int innerHeight, ConsoleColor borderColor) {
    SetColor(borderColor);

    SetConsoleCursor(startCol, topRow);
    std::cout << u8"\u250C"; // ┌
    for (int i = 0; i < innerWidth; ++i) {
        std::cout << u8"\u2500"; // ─
    }
    std::cout << u8"\u2510"; // ┐

    for (int r = 0; r < innerHeight; ++r) {
        SetConsoleCursor(startCol, topRow + 1 + r);
        std::cout << u8"\u2502"; // │
        SetConsoleCursor(startCol + innerWidth + 1, topRow + 1 + r);
        std::cout << u8"\u2502"; // │
    }

    SetConsoleCursor(startCol, topRow + 1 + innerHeight);
    std::cout << u8"\u2514"; // └
    for (int i = 0; i < innerWidth; ++i) {
        std::cout << u8"\u2500"; // ─
    }
    std::cout << u8"\u2518"; // ┘

    SetColor(ConsoleColor::Default);
}

void DrawButtonBox(int startCol, int topRow, int innerWidth, const std::string& label, bool active) {
    ConsoleColor boxColor = active ? ConsoleColor::Green : ConsoleColor::LightBlue;
    SetColor(boxColor);

    SetConsoleCursor(startCol, topRow);
    std::cout << u8"\u250C"; // ┌
    for (int i = 0; i < innerWidth; i++) {
        std::cout << u8"\u2500"; // ─
    }
    std::cout << u8"\u2510"; // ┐

    std::string content = active ? ("* " + label + " *") : ("  " + label + "  ");
    int visualWidth = Utf8DisplayWidth(content);
    int leftPad = (innerWidth - visualWidth) / 2;
    if (leftPad < 0) leftPad = 0;
    int rightPad = innerWidth - leftPad - visualWidth;
    if (rightPad < 0) rightPad = 0;

    SetConsoleCursor(startCol, topRow + 1);
    std::cout << u8"\u2502"; // │
    for (int i = 0; i < leftPad; i++) std::cout << " ";
    std::cout << content;
    for (int i = 0; i < rightPad; i++) std::cout << " ";
    std::cout << u8"\u2502"; // │

    SetConsoleCursor(startCol, topRow + 2);
    std::cout << u8"\u2514"; // └
    for (int i = 0; i < innerWidth; i++) {
        std::cout << u8"\u2500"; // ─
    }
    std::cout << u8"\u2518"; // ┘

    SetColor(ConsoleColor::Default);
}