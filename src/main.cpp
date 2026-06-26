/**
 * Minesweeper — Win32 GUI version.
 *
 * Entry point.  Creates the GUI instance, opens the window, and runs the
 * Windows message loop.
 *
 * Controls:
 *   Left-click   — Reveal cell
 *   Right-click  — Toggle flag
 *   Middle-click — Chord (auto-reveal neighbours)
 *   Click smiley — New game
 *   Press 1/2/3  — Switch difficulty (Beginner / Intermediate / Expert)
 *   Press R      — New game
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "GUI.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/,
                   LPSTR /*lpCmdLine*/, int nCmdShow)
{
    MinesweeperGUI gui(hInstance);

    if (!gui.createWindow(nCmdShow)) {
        MessageBoxW(nullptr,
            L"Failed to create the main window.",
            L"Minesweeper — Error",
            MB_OK | MB_ICONERROR);
        return 1;
    }

    return gui.run();
}
