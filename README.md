# Boolean Logic Tool (C++)

A VS Code and MinGW-compatible C++ console program for working with Boolean expressions.

## Features

- Simplify Boolean expressions using basic replacement rules
- Generate truth tables (1 to 4 variables)
- Display Karnaugh Maps (2 to 4 variables) in Gray code order
- Supports variables `A` to `D`
- Supports operators: `+` (OR), `.` or `*` (AND), `'` / `!` / `~` (NOT), parentheses

## File

- `BOOLEAN.CPP` - Main source file

## Build and Run (Windows + MinGW)

```bash
g++ BOOLEAN.CPP -std=c++17 -Wall -Wextra -pedantic -o BOOLEAN
./BOOLEAN
```

## Example Expression

```text
A+B'C
```

## Notes

- This version is rewritten for modern compilers and does not use Turbo C++ graphics libraries.
- Menu options are terminal-based for portability.
