# Minesweeper

A classic Minesweeper game implemented in C++ with a native Win32 GUI. Features a faithful recreation of the original Windows Minesweeper experience, including double-buffered rendering, three difficulty levels, and complete game logic.

![Difficulty](https://img.shields.io/badge/C%2B%2B-17-blue)  ![Platform](https://img.shields.io/badge/Platform-Windows%20x64-green)  ![GUI](https://img.shields.io/badge/GUI-Win32%20GDI-orange)

---

## Table of Contents

- [Features](#features)
- [Screenshots](#screenshots)
- [Project Structure](#project-structure)
- [Build Instructions](#build-instructions)
  - [Method 1: build.bat (MSVC — Recommended)](#method-1-buildbat-msvc--recommended)
  - [Method 2: CMake](#method-2-cmake)
- [How to Play](#how-to-play)
- [Controls](#controls)
- [Architecture](#architecture)
- [Technical Details](#technical-details)
- [Code Review & Fixes](#code-review--fixes)
- [License](#license)

---

## Features

- 🎮 **Classic Minesweeper gameplay** — reveal cells, flag mines, chord neighbours
- 🪟 **Native Windows GUI** — built with Win32 API and GDI, no external dependencies
- 🎨 **Double-buffered rendering** — smooth, flicker-free drawing
- 📐 **Three difficulty levels** — Beginner (9×9, 10 mines), Intermediate (16×16, 40 mines), Expert (16×30, 99 mines)
- 🛡️ **Safe first click** — mines are generated after the first reveal, guaranteeing your first click never hits a mine
- ⏱️ **Timer** — LED-style counter tracking elapsed seconds
- 🚩 **Mine counter** — shows remaining mines (mines − flags)
- 😊 **Smiley button** — visual game-state indicator and reset button
- ⌨️ **Keyboard shortcuts** — press `1`/`2`/`3` for difficulty, `R` to restart
- 🔢 **Classic number colours** — blue 1, green 2, red 3, navy 4, maroon 5, teal 6, black 7, grey 8

---

## Project Structure

```
├── src/
│   ├── main.cpp              # WinMain entry point — creates window and runs message loop
│   ├── MinesweeperGame.h     # Game logic interface (Cell, GameState, MinesweeperGame)
│   ├── MinesweeperGame.cpp   # Game logic implementation (BFS reveal, mine generation, chord)
│   ├── GUI.h                 # Win32 GUI layer interface (MinesweeperGUI class)
│   └── GUI.cpp               # GUI implementation (drawing, input, timer, window management)
├── build/
│   └── release/
│       └── minesweeper.exe   # Compiled 64-bit Windows executable (~186 KB)
├── build.bat                 # Direct MSVC build script (no CMake required)
├── CMakeLists.txt            # Alternative CMake build (requires CMake 3.14+)
└── README.md                 # This file
```

### Module Responsibilities

| Module | Responsibility |
|---|---|
| `main.cpp` | Application entry point — instantiates `MinesweeperGUI`, creates the window, runs the message pump |
| `MinesweeperGame` | Pure game logic — board state, mine placement, cell reveal (BFS flood-fill), flag toggling, chording, win/loss detection. **No GUI dependency.** |
| `MinesweeperGUI` | Win32 GUI layer — owns a `MinesweeperGame` instance, handles all window messages, GDI rendering (double-buffered), mouse/keyboard input translation, and the 1-second timer |

**Separation of concerns:** `MinesweeperGame` is a pure-logic class with no knowledge of Windows or rendering. It can be unit-tested independently or reused with a different front-end (e.g., a future Qt or console version).

---

## Build Instructions

### Prerequisites

- **Windows 10/11 x64**
- **Visual Studio 2019 BuildTools** (or any VS 2019/2022 edition with C++ workload)

The project compiles to a **self-contained 64-bit executable** (~186 KB, no DLL dependencies beyond system libraries).

### Method 1: build.bat (MSVC — Recommended)

Open `cmd.exe` or PowerShell in the project root and run:

```batch
build.bat
```

For a debug build (with debug symbols, unoptimised):

```batch
build.bat debug
```

The script will:
1. Locate your Visual Studio installation automatically
2. Set up the x64 build environment via `vcvarsall.bat`
3. Compile each `.cpp` file with `/std:c++17 /O2 /MT` (release) or `/std:c++17 /Od /Zi /MTd` (debug)
4. Link into `build\release\minesweeper.exe`

### Method 2: CMake

If you have CMake 3.14+ installed:

```batch
cmake -B build -G "Visual Studio 16 2019" -A x64
cmake --build build --config Release
```

The executable will be at `build\Release\minesweeper.exe`.

#### Compiler Flags

| Flag | Purpose |
|---|---|
| `/std:c++17` | C++17 standard (required for structured bindings) |
| `/utf-8` | UTF-8 source encoding |
| `/EHsc` | C++ exception handling |
| `/MT` | Static CRT linking — self-contained executable |
| `/O2` | Release optimisation |
| `/W4` | High warning level |

---

## How to Play

### Objective

Reveal all cells that do **not** contain a mine. Numbers on revealed cells indicate how many mines are adjacent (including diagonals). Use this information to deduce mine locations.

### Controls

| Action | Input |
|---|---|
| Reveal a cell | **Left-click** on an unrevealed cell |
| Toggle flag | **Right-click** on an unrevealed cell |
| Chord (auto-reveal neighbours) | **Middle-click** on a revealed number cell |
| New game | Click the **smiley face** 😊 or press **R** |
| Beginner (9×9, 10 mines) | Press **1** |
| Intermediate (16×16, 40 mines) | Press **2** |
| Expert (16×30, 99 mines) | Press **3** |

### Chording

When a revealed number cell has exactly as many adjacent flags as its number, middle-clicking it will automatically reveal all non-flagged neighbours. **Warning:** if your flags are placed incorrectly, chording will hit a mine!

### Smiley States

| Face | Meaning |
|---|---|
| 😊 Happy | Game ready — click to start |
| 😮 Surprised | (Reserved for future mouse-down state) |
| 😎 Cool | You win! Click to play again |
| 😵 Dead | Game over — you hit a mine. Click to play again |

---

## Architecture

### Game State Machine

```
  ┌──────────┐
  │  READY   │  ◀── Initial state; mines not yet placed
  └────┬─────┘
       │ First left-click (safe zone guaranteed)
       ▼
  ┌──────────┐
  │ PLAYING  │  ◀── Timer running; player revealing cells
  └──┬───┬───┘
     │   │
     ▼   ▼
┌────────┐  ┌────────┐
│  WON   │  │  LOST  │
└────────┘  └────────┘
```

### Mine Generation (Safe First Click)

1. Collect all cells **except** the clicked cell and its 8 immediate neighbours
2. Partially shuffle the candidate list with Fisher-Yates
3. Mark the first _N_ shuffled cells as mines
4. Pre-compute adjacent-mine counts for the entire board

### Cell Reveal (BFS Flood-Fill)

When a cell with zero adjacent mines is revealed:
1. Mark the cell as revealed
2. If its adjacent-mine count is 0, enqueue all 8 neighbours
3. Repeat until the queue is empty

### Double-Buffered Rendering

To eliminate flicker, all drawing is performed on an off-screen memory bitmap. On `WM_PAINT`, the off-screen buffer is copied to the window in a single `BitBlt` call. The buffer is recreated on `WM_SIZE` to match the current window dimensions.

---

## Technical Details

### Dependencies

**None.** The project uses only the Windows SDK (GDI32, User32, ComCtl32) which ships with every Windows installation. No external libraries, package managers, or runtime installations required.

### Memory Footprint

- 9×9 board: ~200 cells × ~12 bytes = ~2.5 KB
- 30×16 board: ~480 cells × ~12 bytes = ~6 KB
- Executable size: ~186 KB (statically linked)

### Thread Model

Single-threaded. The Windows message pump runs on the main (UI) thread. All game logic executes synchronously in response to input messages — there are no background threads or locks.

---

## Code Review & Fixes

This project underwent a thorough manual code review. The following issues were identified and resolved before the final build:

| # | Severity | Issue | Resolution |
|---|---|---|---|
| 1 | 🔴 High | `chord()` did not check for win condition after revealing neighbours — player could clear the board via chording without triggering a win | Added win-condition check at the end of `chord()` |
| 2 | 🟡 Medium | GDI resources (fonts `hFont_`/`hFontLED_`, brushes `hBrCellHidden_`/`hBrCellRevealed_`/`hBrBg_`, pen `hPenShadow_`) were created in the constructor but never deleted — resource leak over multiple game sessions | Added `safeDeleteGDI` calls in `WM_DESTROY` handler |
| 3 | 🟡 Medium | `drawSmiley()` did not select the black pen (`penBlack`) before drawing features in the WON and LOST branches — eyes, sunglasses, and mouths could render with an incorrect colour | Added `SelectObject(hdc, penBlack)` at the start of LOST and WON branches |
| 4 | 🟢 Low | `drawCell()` created and destroyed a `penShadow` GDI object for every revealed cell — inefficient for large boards (up to 480 cell draws per frame on Expert) | Replaced with a pre-cached `hPenShadow_` member created once in the constructor |
| 5 | 🟢 Low | `MinesweeperGame.h` was missing the `private:` section with member variable declarations — caused compilation failures | Added `private:` block with all member variables |

---

## License

This project is provided for educational and recreational purposes. Feel free to modify, redistribute, and learn from the code.
