#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include "MinesweeperGame.h"

/**
 * Win32 GUI layer for the Minesweeper game.
 *
 * Owns a MinesweeperGame instance and handles all window creation, input,
 * rendering, and timer logic.  Uses double-buffered GDI drawing for smooth
 * visual updates.
 */
class MinesweeperGUI {
public:
    // --- Difficulty presets ------------------------------------------------
    struct Difficulty {
        const wchar_t* name;
        int rows;
        int cols;
        int mines;
    };

    static constexpr Difficulty BEGINNER     = { L"Beginner",     9,  9, 10 };
    static constexpr Difficulty INTERMEDIATE = { L"Intermediate", 16, 16, 40 };
    static constexpr Difficulty EXPERT       = { L"Expert",       16, 30, 99 };

    // --- Constants ---------------------------------------------------------
    static constexpr int CELL_SIZE   = 24;   // Pixels per cell
    static constexpr int MARGIN      = 10;   // Margin around the grid
    static constexpr int HEADER_H    = 56;   // Header area height
    static constexpr int SMILEY_SIZE = 32;   // Smiley button size

    // --- Construction / destruction ----------------------------------------
    MinesweeperGUI(HINSTANCE hInstance);
    ~MinesweeperGUI() = default;

    // --- Entry points ------------------------------------------------------
    bool createWindow(int nCmdShow);
    int  run();

private:
    // --- Window procedure --------------------------------------------------
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

    // --- Drawing -----------------------------------------------------------
    void onPaint(HWND hWnd);
    void drawHeader(HDC hdc);
    void drawCell(HDC hdc, int row, int col);
    void drawSmiley(HDC hdc, int x, int y);
    void drawLEDNumber(HDC hdc, int x, int y, int value, int digits);
    void drawFlag(HDC hdc, int x, int y);
    void drawMine(HDC hdc, int x, int y, bool exploded);

    // --- Input -------------------------------------------------------------
    void onLeftClick(int row, int col);
    void onRightClick(int row, int col);
    void onMiddleClick(int row, int col);
    void onSmileyClick();

    // --- Command handling --------------------------------------------------
    void onCommand(WORD cmd);

    // --- Helpers -----------------------------------------------------------
    void newGame();
    void setDifficulty(const Difficulty& diff);
    void updateWindowSize(HWND hWnd);
    void redraw(HWND hWnd);
    void updateTitle(HWND hWnd);

    /** Convert screen coordinates to grid coordinates. Returns false if
     *  outside the grid area. */
    bool screenToGrid(POINT screen, int& row, int& col) const;

    /** Check if a point is inside the smiley button. */
    bool isSmileyHit(POINT screen) const;

    // --- Member data -------------------------------------------------------
    HINSTANCE        hInstance_;
    HWND             hWnd_ = nullptr;
    HMENU            hMenu_ = nullptr;
    MinesweeperGame  game_;
    const Difficulty* currentDifficulty_ = &BEGINNER;

    // Timer
    UINT_PTR timerId_ = 0;
    int     elapsedSeconds_ = 0;

    // Fonts / pens / brushes (cached GDI objects)
    HFONT   hFont_        = nullptr;
    HFONT   hFontLED_     = nullptr;
    HPEN    hPenShadow_   = nullptr;
    HBRUSH  hBrCellHidden_ = nullptr;
    HBRUSH  hBrCellRevealed_ = nullptr;
    HBRUSH  hBrBg_         = nullptr;

    // Double-buffer
    HBITMAP hMemBitmap_   = nullptr;
    HDC     hMemDC_       = nullptr;
    int     bufferW_ = 0, bufferH_ = 0;

    // Smiley button rect in client coordinates
    RECT smileyRect_ = {0,0,0,0};
};

/** Safe delete for GDI objects. */
template<typename T>
inline void safeDeleteGDI(T& obj) {
    if (obj) { DeleteObject(static_cast<HGDIOBJ>(obj)); obj = nullptr; }
}
