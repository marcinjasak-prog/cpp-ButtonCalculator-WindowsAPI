# Button Calculator (C++17 / Win32 Console API)

A modular Windows console calculator written in **C++17** with a custom Win32 Console UI, keyboard-only navigation (arrow keys + `Enter`), user-defined variables (`let`), built-in constants (`π` / `pi`, `e`), and a recursive-descent parser built around tokens and formal grammar rules.

## Features

* **Modular Architecture:** Separated into a grammar-based calculation engine (`CalculatorEngine`), a Win32 console rendering layer (`ConsoleUI`), and an application controller (`main`).
* **Token & Grammar-Based Evaluation:**
  * Splits input into a stream of tokens (`Token_stream`) and evaluates expressions using recursive descent (`statement` -> `expression` -> `term` -> `primary`).
  * Preserves standard operator precedence and parentheses — e.g., `2 + 2 * 2` evaluates `2 * 2 = 4` first and yields `6` (not `8`), whereas `(2 + 2) * 2` yields `8`.
* **Variables & Built-In Constants:**
  * Pre-populates `pi` (rendered as `π` in the UI) and `e` in the symbol table (`var_table`).
  * Supports runtime variable declarations with `let` (e.g., `let x = 5`, `let y = 2 * x + 3`, `π + e * (x - y)`).
  * Includes a compact 3-row alphabet keypad (`a`–`z`, excluding reserved `e` and `q`) so multi-letter variable names can be entered without typing on the physical keyboard.
  * Prevents accidental redeclaration of an existing variable name within the same session.
* **Custom Console Environment & Controls:**
  * Fixed console window dimensions (`96x57`) with disabled resizing, disabled mouse/QuickEdit input, UTF-8 box-drawing frames, and hidden cursor during operation.
  * Special control buttons navigated with **arrow keys** and triggered with **`Enter`**:
    * `let` — inserts `let ` to begin a new variable declaration.
    * `<-` — deletes the last character from the `EXPRESSION` buffer.
    * `CLR` — clears the entire `EXPRESSION` buffer.
    * `EVAL` — parses and evaluates the expression, displaying the output in `RESULT` and diagnostics in `STATUS`.
    * `QUIT` — restores default console attributes, clears the screen, and exits cleanly.

## Inspiration & Reference Material

This project is inspired by the calculator implementation in **Bjarne Stroustrup's** *Programming: Principles and Practice Using C++* (2nd ed., Section 7.8.3 "Predefined names" and Chapters 6–7). Original reference source files from the book (`Bjarne_Stroustrup_PPP_calculator.cpp` and `std_lib_facilities.h`) are included in `docs/Bjarne Stroustrup PPP calculator/`.

## Screenshots

### Console Calculator Interface

![Console Calculator](docs/graphics/calculator.png)

### Reference Book (*Programming: Principles and Practice Using C++*)

![Programming: Principles and Practice Using C++](docs/graphics/PPP%20B.Stroustrup.png)