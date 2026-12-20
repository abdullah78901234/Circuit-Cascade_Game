# Circuit Cascade

A modular C++ puzzle game where players rotate and swap wire tiles on an 8x8 grid to route power from a source (`S`) to batteries (`B`) and trigger multi-stage cascade scoring.

Developed by **Muhammad Abdullah** & **Minahil**.

## Overview

**Circuit Cascade** was refactored into a Phase 3 modular C++ architecture focused on clean function boundaries, defensive input handling, deterministic testability, and persistent high scores—without relying on `atoi` or external game frameworks.

## Key Features

- **4 Handcrafted Levels & Targets:** *First Spark*, *Twin Cells*, *Power Grid*, and *Overload*, each with distinct move limits, target scores, and hint budgets.
- **Cascade Scoring Engine:** Connects paths via BFS (`findNetwork`) and resolves up to 10 cascade stages (`resolveCascades`) with stage multipliers (`1x`, `2x`, up to `3x`) and remaining-move completion bonuses.
- **Move Validation & Hint Solver:**
  - `checkRotate` and `checkSwap` guard board bounds, fixed tiles (`S`/`B`), and no-op moves.
  - `findHint` simulates legal rotations and swaps on a copied board to suggest high-impact moves without mutating live state.
- **Custom Input & Parsing Pipeline:** Uses `readLine`, `trimSpaces`, `splitTokens`, `toUpperText`, and a custom `parseInt` implementation (no `atoi`) to handle commands like `R row col`, `S row col U/D/L/R`, `H`, `HELP`, and `Q`.
- **Persistent High Scores:** Loads and saves the top 5 scores in `highscores.txt` with all-or-nothing validation so corrupted files safely fall back to an empty table instead of crashing.
- **ANSI Terminal Rendering:** Displays a 3-line-per-cell 8x8 board with color-coded power states and enables Windows Virtual Terminal Processing when supported.
- **Dev Test Boards:** Supports `DEV_TEST` (`1`–`4`) to launch levels from fixed `TEST_BOARD` layouts (`V1`–`V4`) for repeatable verification.

## Controls & Commands

- `R <row> <col>` — Rotate a tile 90° clockwise (e.g., `R 4 2`)
- `S <row> <col> <U|D|L|R>` — Swap a tile with an adjacent neighbor (e.g., `S 4 2 R`)
- `H` / `HINT` — Show a simulated move suggestion (uses 1 hint, 0 moves)
- `HELP` — Display commands and symbol legend
- `Q` / `QUIT` — Quit the current level (with confirmation)

## Build & Run (Windows / MSVC)

1. Open the source file in Visual Studio (or a Windows C++ developer prompt).
2. Ensure `DEV_TEST` is set to `0` for normal gameplay.
3. Build and run in **x64 / Win32 Console** mode.

> Note: The code uses `<windows.h>` for console ANSI color support and `_CRT_SECURE_NO_WARNINGS` for C-string utilities, so it targets Windows out of the box.

## Engineering Highlights (For Portfolio / LinkedIn)

- **Modular Refactoring:** Separated board generation, BFS network traversal, move checks, cascade resolution, rendering, and file I/O into focused functions.
- **Warning-Aware C++:** Addressed narrowing conversions with explicit `static_cast` and preserved `main()` variable parity across phases.
- **Fault-Tolerant Persistence:** Validated player names, score bounds, and level ranges before populating the high-score table.
