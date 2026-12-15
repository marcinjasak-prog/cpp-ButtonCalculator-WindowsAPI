#include "CalculatorEngine.hpp"
#include "ConsoleUI.hpp"

#include <conio.h>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

    enum class CalcAction {
        AppendText,
        Backspace,
        ClearExpr,
        Evaluate,
        Quit
    };

    struct CalcButton {
        std::string label;
        std::string insert_text;
        CalcAction action;
    };

    struct GridLayoutConfig {
        int gridStartX;
        int mainCols;
        int mainBoxW;
        int mainGapX;
        int letterBoxW;
        int lastLetterStartOffset;
    };

    std::string FormatDoubleResult(double val) {
        std::ostringstream oss;
        oss << std::setprecision(10) << val;
        std::string out = oss.str();

        if (out.find('.') != std::string::npos && out.find_first_of("eE") == std::string::npos) {
            while (!out.empty() && out.back() == '0') {
                out.pop_back();
            }
            if (!out.empty() && out.back() == '.') {
                out.pop_back();
            }
        }
        return out;
    }

    std::string FormatExpressionForDisplay(const std::string& expr) {
        std::string out;
        out.reserve(expr.size());

        for (size_t i = 0; i < expr.size();) {
            if (i + 1 < expr.size() && expr[i] == 'p' && expr[i + 1] == 'i') {
                bool prevIdent = (i > 0) &&
                    (std::isalnum(static_cast<unsigned char>(expr[i - 1])) || expr[i - 1] == '_');
                bool nextIdent = (i + 2 < expr.size()) &&
                    (std::isalnum(static_cast<unsigned char>(expr[i + 2])) || expr[i + 2] == '_');
                if (!prevIdent && !nextIdent) {
                    out += u8"\u03C0";
                    i += 2;
                    continue;
                }
            }
            out += expr[i];
            ++i;
        }
        return out;
    }

    int DisplayColumnWidth(const std::string& s) {
        int cols = 0;
        for (unsigned char c : s) {
            if ((c & 0xC0) != 0x80) {
                ++cols;
            }
        }
        return cols;
    }

    void DrawControlsNotice(int leftCol, int topRow) {
        const std::string line1 = ">>> Keyboard controls only (mouse clicks are not supported). <<<";
        const std::string coreText = "Control keys: arrows + Enter";
        const int innerSpan = static_cast<int>(line1.size()) - 6;
        const int leftPad = (innerSpan - static_cast<int>(coreText.size())) / 2;
        const int rightPad = innerSpan - leftPad - static_cast<int>(coreText.size());
        const std::string line2 = ">>>" + std::string(static_cast<size_t>(leftPad), ' ')
            + coreText
            + std::string(static_cast<size_t>(rightPad), ' ') + "<<<";

        SetColor(ConsoleColor::Yellow);
        SetConsoleCursor(leftCol, topRow);
        std::cout << line1;
        SetConsoleCursor(leftCol, topRow + 1);
        std::cout << line2;
        SetColor(ConsoleColor::Default);
    }

    void DrawDisplayPanel(int leftCol, int topRow, int boxInnerWidth,
        const std::string& exprBuffer, const std::string& lastResult,
        const std::string& statusMsg, bool isError) {
        DrawPanelBox(leftCol, topRow, boxInnerWidth, 3, ConsoleColor::White);

        const int contentCol = leftCol + 2;
        const int maxValueWidth = boxInnerWidth - 15;

        SetColor(ConsoleColor::LightBlue);
        SetConsoleCursor(contentCol, topRow + 1);
        std::cout << "EXPRESSION: ";
        SetColor(ConsoleColor::White);
        std::string shownExpr = exprBuffer.empty()
            ? std::string("<empty>")
            : FormatExpressionForDisplay(exprBuffer);
        while (maxValueWidth > 4 && DisplayColumnWidth(shownExpr) > maxValueWidth && !shownExpr.empty()) {
            shownExpr.erase(0, 1);
            while (!shownExpr.empty() && ((static_cast<unsigned char>(shownExpr[0]) & 0xC0) == 0x80)) {
                shownExpr.erase(0, 1);
            }
        }
        std::cout << shownExpr;
        int exprPad = maxValueWidth - DisplayColumnWidth(shownExpr);
        if (exprPad > 0) std::cout << std::string(static_cast<size_t>(exprPad), ' ');

        SetColor(ConsoleColor::LightBlue);
        SetConsoleCursor(contentCol, topRow + 2);
        std::cout << "RESULT:     ";
        SetColor(ConsoleColor::White);
        std::string shownRes = lastResult.empty() ? std::string("-") : lastResult;
        if (maxValueWidth > 4 && static_cast<int>(shownRes.size()) > maxValueWidth) {
            shownRes = shownRes.substr(shownRes.size() - static_cast<size_t>(maxValueWidth));
        }
        std::cout << shownRes;
        int resPad = maxValueWidth - static_cast<int>(shownRes.size());
        if (resPad > 0) std::cout << std::string(static_cast<size_t>(resPad), ' ');

        SetColor(ConsoleColor::LightBlue);
        SetConsoleCursor(contentCol, topRow + 3);
        std::cout << "STATUS:     ";
        SetColor(isError ? ConsoleColor::Red : ConsoleColor::White);
        std::string shownStatus = statusMsg;
        while (maxValueWidth > 4 && DisplayColumnWidth(shownStatus) > maxValueWidth && !shownStatus.empty()) {
            shownStatus.pop_back();
            while (!shownStatus.empty() && ((static_cast<unsigned char>(shownStatus.back()) & 0xC0) == 0x80)) {
                shownStatus.pop_back();
            }
        }
        std::cout << shownStatus;
        int statusPad = maxValueWidth - DisplayColumnWidth(shownStatus);
        if (statusPad > 0) std::cout << std::string(static_cast<size_t>(statusPad), ' ');

        SetColor(ConsoleColor::Default);
    }

    int LetterButtonColumnX(int gridStartX, int colIndex, int letterBoxW, int lastButtonStartOffset) {
        constexpr int letterCols = 8;
        const int buttonOuterW = letterBoxW + 2;
        const int totalButtonsW = letterCols * buttonOuterW;
        const int totalGapSpan = lastButtonStartOffset - totalButtonsW;
        const int gapsCount = letterCols - 1;

        int x = gridStartX;
        for (int i = 0; i < colIndex; ++i) {
            int gapBeforeNext = (totalGapSpan * (i + 1)) / gapsCount - (totalGapSpan * i) / gapsCount;
            x += buttonOuterW + gapBeforeNext;
        }
        return x;
    }

    void GetButtonGeometry(const GridLayoutConfig& cfg, int rowCols, int colIndex, int& outX, int& outInnerW) {
        const bool isLetterRow = (rowCols > cfg.mainCols);
        if (isLetterRow) {
            outInnerW = cfg.letterBoxW;
            outX = LetterButtonColumnX(cfg.gridStartX, colIndex, cfg.letterBoxW, cfg.lastLetterStartOffset);
        }
        else {
            outInnerW = cfg.mainBoxW;
            outX = cfg.gridStartX + colIndex * (cfg.mainBoxW + cfg.mainGapX);
        }
    }

    int ButtonCenterX(const GridLayoutConfig& cfg, int rowCols, int colIndex) {
        int x = 0;
        int innerW = 0;
        GetButtonGeometry(cfg, rowCols, colIndex, x, innerW);
        return x + (innerW + 2) / 2;
    }

    int FindClosestColumnInRow(const GridLayoutConfig& cfg, int curRowCols, int curCol, int targetRowCols) {
        if (targetRowCols <= 0) return 0;
        if (curRowCols == targetRowCols) {
            return (curCol < targetRowCols) ? curCol : (targetRowCols - 1);
        }

        const int targetCenter = ButtonCenterX(cfg, curRowCols, curCol);
        int bestCol = 0;
        int bestDist = std::abs(ButtonCenterX(cfg, targetRowCols, 0) - targetCenter);

        for (int c = 1; c < targetRowCols; ++c) {
            int dist = std::abs(ButtonCenterX(cfg, targetRowCols, c) - targetCenter);
            if (dist < bestDist) {
                bestDist = dist;
                bestCol = c;
            }
        }
        return bestCol;
    }

} // namespace

int main() {
    SetConsoleOutputCP(CP_UTF8);

    constexpr int cols = 96;
    constexpr int rows = 57;

    SetConsoleTitleA("Calculator - Marcin Jasak");
    SetConsoleSize(cols, rows);
    LockConsoleWindowSize();
    ConfigureConsoleWindowButtons();
    DisableConsoleMouseInput();
    SetConsoleCursorVisible(false);

    reset_variables_with_defaults();

    const std::vector<std::vector<CalcButton>> grid = {
        {
            { "7",   "7",    CalcAction::AppendText },
            { "8",   "8",    CalcAction::AppendText },
            { "9",   "9",    CalcAction::AppendText },
            { "+",   " + ",  CalcAction::AppendText },
            { "<-",  "",     CalcAction::Backspace  }
        },
        {
            { "4",   "4",    CalcAction::AppendText },
            { "5",   "5",    CalcAction::AppendText },
            { "6",   "6",    CalcAction::AppendText },
            { "-",   " - ",  CalcAction::AppendText },
            { "CLR", "",     CalcAction::ClearExpr  }
        },
        {
            { "1",   "1",    CalcAction::AppendText },
            { "2",   "2",    CalcAction::AppendText },
            { "3",   "3",    CalcAction::AppendText },
            { "*",   " * ",  CalcAction::AppendText },
            { "(",   "( ",   CalcAction::AppendText }
        },
        {
            { "0",   "0",    CalcAction::AppendText },
            { ".",   ".",    CalcAction::AppendText },
            { "%",   " % ",  CalcAction::AppendText },
            { "/",   " / ",  CalcAction::AppendText },
            { ")",   " )",   CalcAction::AppendText }
        },
        {
            { u8"\u03C0", "pi", CalcAction::AppendText },
            { "e",        "e",  CalcAction::AppendText },
            { "let",      "let ", CalcAction::AppendText },
            { "=",        " = ", CalcAction::AppendText },
            { "EVAL",     "",   CalcAction::Evaluate   }
        },
        {
            { "a", "a", CalcAction::AppendText },
            { "b", "b", CalcAction::AppendText },
            { "c", "c", CalcAction::AppendText },
            { "d", "d", CalcAction::AppendText },
            { "f", "f", CalcAction::AppendText },
            { "g", "g", CalcAction::AppendText },
            { "h", "h", CalcAction::AppendText },
            { "i", "i", CalcAction::AppendText }
        },
        {
            { "j", "j", CalcAction::AppendText },
            { "k", "k", CalcAction::AppendText },
            { "l", "l", CalcAction::AppendText },
            { "m", "m", CalcAction::AppendText },
            { "n", "n", CalcAction::AppendText },
            { "o", "o", CalcAction::AppendText },
            { "p", "p", CalcAction::AppendText },
            { "r", "r", CalcAction::AppendText }
        },
        {
            { "s", "s", CalcAction::AppendText },
            { "t", "t", CalcAction::AppendText },
            { "u", "u", CalcAction::AppendText },
            { "v", "v", CalcAction::AppendText },
            { "w", "w", CalcAction::AppendText },
            { "x", "x", CalcAction::AppendText },
            { "y", "y", CalcAction::AppendText },
            { "z", "z", CalcAction::AppendText }
        }
    };

    const CalcButton quitBtn{ "QUIT", "", CalcAction::Quit };

    const int startX = 5;
    const int noticeY = 8;
    const int displayY = 14;
    const int gridFrameTop = 19;

    const int mainCols = 5;
    const int mainBoxW = 11;
    const int mainGapX = 2;

    const int letterBoxW = 5;
    const int letterOuterW = letterBoxW + 2;
    const int mainRightOffset = mainCols * (mainBoxW + 2) + (mainCols - 1) * mainGapX;
    const int lastLetterStartOffset = mainRightOffset - letterOuterW - 2;

    const int rowH = 3;
    const int numRows = static_cast<int>(grid.size());
    const int frameInnerWidth = mainCols * mainBoxW + (mainCols - 1) * mainGapX + 4;
    const int frameInnerHeight = numRows * rowH + 1;
    const int gridStartX = startX + 2;
    const int gridStartY = gridFrameTop + 1;

    const GridLayoutConfig layoutCfg{
        gridStartX, mainCols, mainBoxW, mainGapX, letterBoxW, lastLetterStartOffset
    };

    int curRow = 4;
    int curCol = 4; // Default on "EVAL"
    bool onQuitRow = false;

    std::string exprBuffer;
    std::string lastResult;
    std::string statusMsg = "Arrows + Enter (e.g. let x = 5 -> EVAL).";
    bool isError = false;

    system("cls");
    DrawCalculatorBanner(startX);
    DrawControlsNotice(startX, noticeY);
    DrawDisplayPanel(startX, displayY, frameInnerWidth, exprBuffer, lastResult, statusMsg, isError);
    DrawPanelBox(startX, gridFrameTop, frameInnerWidth, frameInnerHeight, ConsoleColor::White);

    while (true) {
        for (int r = 0; r < numRows; ++r) {
            const int rowCols = static_cast<int>(grid[r].size());
            for (int c = 0; c < rowCols; ++c) {
                bool active = (!onQuitRow && r == curRow && c == curCol);
                int btnX = 0;
                int bw = 0;
                GetButtonGeometry(layoutCfg, rowCols, c, btnX, bw);

                DrawButtonBox(btnX,
                    gridStartY + r * rowH,
                    bw,
                    grid[r][c].label,
                    active);
            }
        }

        DrawButtonBox(startX,
            gridFrameTop + frameInnerHeight + 2,
            15,
            quitBtn.label,
            onQuitRow);

        int ch = _getch();
        if (ch == 0 || ch == 224) {
            int ext = _getch();
            if (!onQuitRow) {
                const int curRowCols = static_cast<int>(grid[curRow].size());
                if (ext == 75) {
                    curCol = (curCol + curRowCols - 1) % curRowCols;
                }
                else if (ext == 77) {
                    curCol = (curCol + 1) % curRowCols;
                }
                else if (ext == 72) {
                    int nextRow = (curRow + numRows - 1) % numRows;
                    int nextRowCols = static_cast<int>(grid[nextRow].size());
                    curCol = FindClosestColumnInRow(layoutCfg, curRowCols, curCol, nextRowCols);
                    curRow = nextRow;
                }
                else if (ext == 80) {
                    if (curRow == numRows - 1) {
                        onQuitRow = true;
                    }
                    else {
                        int nextRow = curRow + 1;
                        int nextRowCols = static_cast<int>(grid[nextRow].size());
                        curCol = FindClosestColumnInRow(layoutCfg, curRowCols, curCol, nextRowCols);
                        curRow = nextRow;
                    }
                }
            }
            else {
                if (ext == 72) {
                    onQuitRow = false;
                    curRow = numRows - 1;
                    int lastRowCols = static_cast<int>(grid[curRow].size());
                    if (curCol >= lastRowCols) {
                        curCol = lastRowCols - 1;
                    }
                }
            }
        }
        else if (ch == 13) {
            const CalcButton& chosen = onQuitRow ? quitBtn : grid[curRow][curCol];
            isError = false;

            switch (chosen.action) {
            case CalcAction::AppendText:
                exprBuffer += chosen.insert_text;
                statusMsg = "Added: " + chosen.label;
                break;

            case CalcAction::Backspace:
                if (!exprBuffer.empty()) {
                    exprBuffer.pop_back();
                    statusMsg = "Removed last character.";
                }
                else {
                    statusMsg = "Expression is already empty.";
                }
                break;

            case CalcAction::ClearExpr:
                exprBuffer.clear();
                statusMsg = "Expression cleared.";
                break;

            case CalcAction::Evaluate:
                if (exprBuffer.empty()) {
                    isError = true;
                    statusMsg = "No expression to evaluate.";
                    break;
                }
                try {
                    double val = evaluate_line(exprBuffer);
                    lastResult = FormatDoubleResult(val);
                    statusMsg = "Evaluated successfully.";
                    exprBuffer.clear();
                }
                catch (const std::exception& ex) {
                    isError = true;
                    statusMsg = ex.what();
                }
                break;

            case CalcAction::Quit:
                SetColor(ConsoleColor::Default);
                SetConsoleCursorVisible(true);
                system("cls");
                return 0;
            }

            DrawDisplayPanel(startX, displayY, frameInnerWidth, exprBuffer, lastResult, statusMsg, isError);
        }
    }
}