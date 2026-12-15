\# Button Calculator (C++ / WinAPI)



A keyboard-driven C++ console calculator with a custom WinAPI interface, arrow + `Enter` navigation, variable declarations (`let`), built-in constants (`π` / `pi`, `e`), and a recursive-descent parser built around tokens and grammar rules.



\## Inspiration and Reference Material



The project is inspired by the calculator example in \*\*Bjarne Stroustrup's\*\* \*Programming: Principles and Practice Using C++\* (2nd ed., Section 7.8.3 "Predefined names" and Chapters 6–7). Reference files from the book are kept in `docs/Bjarne Stroustrup PPP calculator/` (`Bjarne\_Stroustrup\_PPP\_calculator.cpp` and `std\_lib\_facilities.h`), while UI and book screenshots live in `docs/graphics/`.



| Console Calculator | Reference Book |

| :---: | :---: |

| !\[Console Calculator](docs/graphics/calculator.png) | !\[Programming: Principles and Practice Using C++](docs/graphics/PPP%20B.Stroustrup.png) |



\## How the Engine Works (Tokens and Grammar)



Instead of evaluating expressions left-to-right without precedence, `CalculatorEngine` splits input into \*\*tokens\*\* (`Token\_stream`) and parses them according to a grammar hierarchy:



\* \*\*`statement`\*\* — handles variable declarations (`let`) or delegates to `expression`.

\* \*\*`expression`\*\* — handles addition (`+`) and subtraction (`-`).

\* \*\*`term`\*\* — binds tighter than `expression` and handles multiplication (`\*`), division (`/`), and modulo (`%`).

\* \*\*`primary`\*\* — has the highest precedence: handles numeric literals, variable/constant names, unary `+` / `-`, and parenthesized subexpressions `(...)`.



This preserves standard operator precedence and parentheses:



\* `2 + 2 \* 2` evaluates `2 \* 2 = 4` first and then `2 + 4 = 6` (not `8`).

\* `(2 + 2) \* 2` evaluates the parenthesized sum first and yields `8`.



\## Variables and Constants



\* \*\*Built-in constants:\*\* initializes `pi` (rendered as `π` in the UI) and `e` in the variable table.

\* \*\*Variable declarations (`let`):\*\* defines a new variable initialized with an expression, for example:

&#x20; \* `let x = 5` -> `EVAL`

&#x20; \* `let y = 2 \* x + 3` -> `EVAL`

&#x20; \* `π + e \* (x - y)` -> `EVAL`

\* \*\*Letter keypad:\*\* compact lower rows let you build variable names directly with arrow keys and `Enter`.

\* \*\*Single declaration per name:\*\* `var\_table` prevents declaring the same variable name twice during a session.



\## Controls and Special Buttons



Navigation uses \*\*arrow keys\*\* (`Left`, `Right`, `Up`, `Down`) and \*\*`Enter`\*\* (mouse input is disabled):



\* \*\*`let`\*\* — inserts `let ` to start a variable declaration.

\* \*\*`<-`\*\* — deletes the last character from the current `EXPRESSION` buffer.

\* \*\*`CLR`\*\* — clears the entire `EXPRESSION` buffer.

\* \*\*`EVAL`\*\* — parses and evaluates the current expression, updating `RESULT` and `STATUS`.

\* \*\*`QUIT`\*\* — restores default console settings, clears the screen, and exits the application.

