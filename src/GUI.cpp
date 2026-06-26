#include "GUI.h"

#include <cstdio>
#include <cmath>

// Link required system libraries.
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdi32.lib")

// Menu command IDs
enum {
    IDM_NEWGAME = 1001,
    IDM_BEGINNER,
    IDM_INTERMEDIATE,
    IDM_EXPERT,
    IDM_EXIT,
    IDM_ABOUT
};

// ---------------------------------------------------------------------------
//  Helper: create a font
// ---------------------------------------------------------------------------
static HFONT createFont(int height, int weight, const wchar_t* face)
{
    return CreateFontW(
        height, 0, 0, 0, weight,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
        face);
}

// ---------------------------------------------------------------------------
//  Constructor
// ---------------------------------------------------------------------------

MinesweeperGUI::MinesweeperGUI(HINSTANCE hInstance)
    : hInstance_(hInstance)
    , game_(BEGINNER.rows, BEGINNER.cols, BEGINNER.mines)
{
    // Pre-create GDI objects.
    hFont_    = createFont(18, FW_BOLD, L"Segoe UI");
    hFontLED_ = createFont(24, FW_BOLD, L"Consolas");
    hPenShadow_ = CreatePen(PS_SOLID, 1, RGB(128, 128, 128));

    hBrCellHidden_   = CreateSolidBrush(RGB(192, 192, 192));
    hBrCellRevealed_ = CreateSolidBrush(RGB(210, 210, 210));
    hBrBg_           = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
}

// ---------------------------------------------------------------------------
//  Window creation
// ---------------------------------------------------------------------------

bool MinesweeperGUI::createWindow(int nCmdShow)
{
    // Register window class.
    const wchar_t CLASS_NAME[] = L"MinesweeperMainWindow";

    WNDCLASSW wc = {};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance_;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = hBrBg_;
    wc.lpszClassName = CLASS_NAME;

    RegisterClassW(&wc);

    // Compute required client area size.
    int clientW = MARGIN * 2 + currentDifficulty_->cols * CELL_SIZE;
    int clientH = HEADER_H + currentDifficulty_->rows * CELL_SIZE + MARGIN;

    RECT rect = {0, 0, clientW, clientH};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX, TRUE);

    hWnd_ = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Minesweeper",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        nullptr,
        nullptr,
        hInstance_,
        this);   // Pass GUI pointer via lpParam.

    if (!hWnd_) return false;

    ShowWindow(hWnd_, nCmdShow);
    UpdateWindow(hWnd_);

    return true;
}

// ---------------------------------------------------------------------------
//  Message loop
// ---------------------------------------------------------------------------

int MinesweeperGUI::run()
{
    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return static_cast<int>(msg.wParam);
}

// ---------------------------------------------------------------------------
//  Static window procedure  (forwards to instance)
// ---------------------------------------------------------------------------

LRESULT CALLBACK MinesweeperGUI::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    MinesweeperGUI* gui = nullptr;

    if (msg == WM_NCCREATE) {
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        gui = static_cast<MinesweeperGUI*>(cs->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(gui));
    } else {
        gui = reinterpret_cast<MinesweeperGUI*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
    }

    if (gui) {
        return gui->handleMessage(hWnd, msg, wParam, lParam);
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
//  Instance message handler
// ---------------------------------------------------------------------------

LRESULT MinesweeperGUI::handleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {

    case WM_CREATE: {
        updateTitle(hWnd);

        // --- Create menu bar ---
        hMenu_ = CreateMenu();

        // Game menu
        HMENU hGameMenu = CreateMenu();
        AppendMenuW(hGameMenu, MF_STRING,         IDM_NEWGAME,     L"&New Game\tR");
        AppendMenuW(hGameMenu, MF_SEPARATOR,      0,               nullptr);
        AppendMenuW(hGameMenu, MF_STRING,         IDM_BEGINNER,    L"&Beginner\t1");
        AppendMenuW(hGameMenu, MF_STRING,         IDM_INTERMEDIATE,L"&Intermediate\t2");
        AppendMenuW(hGameMenu, MF_STRING,         IDM_EXPERT,      L"&Expert\t3");
        AppendMenuW(hGameMenu, MF_SEPARATOR,      0,               nullptr);
        AppendMenuW(hGameMenu, MF_STRING,         IDM_EXIT,        L"E&xit");

        AppendMenuW(hMenu_, MF_POPUP, (UINT_PTR)hGameMenu, L"&Game");

        // Help menu
        HMENU hHelpMenu = CreateMenu();
        AppendMenuW(hHelpMenu, MF_STRING, IDM_ABOUT, L"&About Minesweeper...");
        AppendMenuW(hMenu_, MF_POPUP, (UINT_PTR)hHelpMenu, L"&Help");

        SetMenu(hWnd, hMenu_);
        DrawMenuBar(hWnd);

        // Set initial difficulty checkmark.
        CheckMenuItem(hMenu_, IDM_BEGINNER, MF_CHECKED);

        // Adjust window size to account for menu bar.
        updateWindowSize(hWnd);

        // Create a 1-second timer (not started until first click).
        timerId_ = SetTimer(hWnd, 1, 1000, nullptr);
        return 0;
    }

    case WM_DESTROY:
        if (timerId_) { KillTimer(hWnd, timerId_); timerId_ = 0; }
        // Clean up cached GDI resources.
        safeDeleteGDI(hFont_);
        safeDeleteGDI(hFontLED_);
        safeDeleteGDI(hBrCellHidden_);
        safeDeleteGDI(hBrCellRevealed_);
        safeDeleteGDI(hBrBg_);
        safeDeleteGDI(hPenShadow_);
        safeDeleteGDI(hMemBitmap_);
        if (hMemDC_) { DeleteDC(hMemDC_); hMemDC_ = nullptr; }
        PostQuitMessage(0);
        return 0;

    case WM_SIZE: {
        // Recreate double-buffer bitmap when the window resizes.
        int w = LOWORD(lParam);
        int h = HIWORD(lParam);
        if (w != bufferW_ || h != bufferH_) {
            safeDeleteGDI(hMemBitmap_);
            if (hMemDC_) { DeleteDC(hMemDC_); hMemDC_ = nullptr; }
            HDC hdc = GetDC(hWnd);
            hMemDC_ = CreateCompatibleDC(hdc);
            hMemBitmap_ = CreateCompatibleBitmap(hdc, w, h);
            SelectObject(hMemDC_, hMemBitmap_);
            ReleaseDC(hWnd, hdc);
            bufferW_ = w;
            bufferH_ = h;
        }
        return 0;
    }

    case WM_TIMER:
        if (wParam == 1) {
            if (game_.getState() == GameState::PLAYING) {
                ++elapsedSeconds_;
                if (elapsedSeconds_ > 999) elapsedSeconds_ = 999;
                // Redraw only the header area.
                RECT r = {0, 0, bufferW_, HEADER_H};
                InvalidateRect(hWnd, &r, FALSE);
            }
        }
        return 0;

    case WM_PAINT:
        onPaint(hWnd);
        return 0;

    case WM_LBUTTONDOWN: {
        POINT pt = { LOWORD(lParam), HIWORD(lParam) };
        if (isSmileyHit(pt)) {
            onSmileyClick();
        } else {
            int row, col;
            if (screenToGrid(pt, row, col)) {
                onLeftClick(row, col);
            }
        }
        return 0;
    }

    case WM_RBUTTONDOWN: {
        POINT pt = { LOWORD(lParam), HIWORD(lParam) };
        int row, col;
        if (screenToGrid(pt, row, col)) {
            onRightClick(row, col);
        }
        return 0;
    }

    case WM_MBUTTONDOWN: {
        POINT pt = { LOWORD(lParam), HIWORD(lParam) };
        int row, col;
        if (screenToGrid(pt, row, col)) {
            onMiddleClick(row, col);
        }
        return 0;
    }

    case WM_KEYDOWN:
        // Keyboard shortcuts.
        switch (wParam) {
        case 'R': newGame(); break;
        case '1': setDifficulty(BEGINNER);     break;
        case '2': setDifficulty(INTERMEDIATE); break;
        case '3': setDifficulty(EXPERT);       break;
        }
        return 0;

    case WM_COMMAND:
        onCommand(LOWORD(wParam));
        return 0;

    case WM_LBUTTONDBLCLK:
        // Treat double-click as single click on smiley.
        {
            POINT pt = { LOWORD(lParam), HIWORD(lParam) };
            if (isSmileyHit(pt)) onSmileyClick();
        }
        return 0;

    // Disable right-click context menu on the window.
    case WM_CONTEXTMENU:
        return 0;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
//  Coordinate helpers
// ---------------------------------------------------------------------------

bool MinesweeperGUI::screenToGrid(POINT pt, int& row, int& col) const
{
    int x0 = MARGIN;
    int y0 = HEADER_H;

    int x = pt.x - x0;
    int y = pt.y - y0;

    if (x < 0 || y < 0) return false;

    col = x / CELL_SIZE;
    row = y / CELL_SIZE;

    if (col >= currentDifficulty_->cols || row >= currentDifficulty_->rows) return false;

    // Also check that click is not on the very edge (gap between cells).
    if (x % CELL_SIZE >= CELL_SIZE - 1 || y % CELL_SIZE >= CELL_SIZE - 1) return false;

    return true;
}

bool MinesweeperGUI::isSmileyHit(POINT pt) const
{
    return PtInRect(&smileyRect_, pt);
}

// ---------------------------------------------------------------------------
//  Game actions
// ---------------------------------------------------------------------------

void MinesweeperGUI::onLeftClick(int row, int col)
{
    if (game_.getState() == GameState::WON || game_.getState() == GameState::LOST) return;

    elapsedSeconds_ = 0; // Ensure timer starts fresh.
    bool hitMine = game_.reveal(row, col);

    if (hitMine) {
        updateTitle(hWnd_);
    } else if (game_.getState() == GameState::WON) {
        updateTitle(hWnd_);
    } else if (game_.getState() == GameState::PLAYING) {
        updateTitle(hWnd_);
    }

    redraw(hWnd_);
}

void MinesweeperGUI::onRightClick(int row, int col)
{
    if (game_.getState() == GameState::WON || game_.getState() == GameState::LOST) return;

    game_.toggleFlag(row, col);
    redraw(hWnd_);
}

void MinesweeperGUI::onMiddleClick(int row, int col)
{
    if (game_.getState() != GameState::PLAYING) return;

    bool hitMine = game_.chord(row, col);
    if (hitMine) {
        updateTitle(hWnd_);
    } else if (game_.getState() == GameState::WON) {
        updateTitle(hWnd_);
    }
    redraw(hWnd_);
}

void MinesweeperGUI::onSmileyClick()
{
    newGame();
}

// ---------------------------------------------------------------------------
//  Command handling  (menu items)
// ---------------------------------------------------------------------------

void MinesweeperGUI::onCommand(WORD cmd)
{
    switch (cmd) {
    case IDM_NEWGAME:
        newGame();
        break;
    case IDM_BEGINNER:
        setDifficulty(BEGINNER);
        break;
    case IDM_INTERMEDIATE:
        setDifficulty(INTERMEDIATE);
        break;
    case IDM_EXPERT:
        setDifficulty(EXPERT);
        break;
    case IDM_EXIT:
        DestroyWindow(hWnd_);
        break;
    case IDM_ABOUT:
        MessageBoxW(hWnd_,
            L"Minesweeper — Classic puzzle game\r\n\r\n"
            L"Built with C++17 and Win32 GDI\r\n"
            L"No external dependencies\r\n\r\n"
            L"Controls:\r\n"
            L"  Left-click  — Reveal cell\r\n"
            L"  Right-click — Toggle flag\r\n"
            L"  Middle-click — Chord\r\n"
            L"  1 / 2 / 3   — Difficulty\r\n"
            L"  R           — New game",
            L"About Minesweeper",
            MB_OK | MB_ICONINFORMATION);
        break;
    }
}

// ---------------------------------------------------------------------------
//  Game management
// ---------------------------------------------------------------------------

void MinesweeperGUI::newGame()
{
    game_ = MinesweeperGame(currentDifficulty_->rows, currentDifficulty_->cols, currentDifficulty_->mines);
    elapsedSeconds_ = 0;
    updateTitle(hWnd_);
    redraw(hWnd_);
}

void MinesweeperGUI::setDifficulty(const Difficulty& diff)
{
    currentDifficulty_ = &diff;

    // Update menu checkmarks to reflect the current difficulty.
    if (hMenu_) {
        CheckMenuItem(hMenu_, IDM_BEGINNER,     MF_UNCHECKED);
        CheckMenuItem(hMenu_, IDM_INTERMEDIATE, MF_UNCHECKED);
        CheckMenuItem(hMenu_, IDM_EXPERT,       MF_UNCHECKED);

        UINT id = IDM_BEGINNER;
        if (&diff == &INTERMEDIATE) id = IDM_INTERMEDIATE;
        else if (&diff == &EXPERT) id = IDM_EXPERT;
        CheckMenuItem(hMenu_, id, MF_CHECKED);
    }

    updateWindowSize(hWnd_);
    newGame();
}

void MinesweeperGUI::updateWindowSize(HWND hWnd)
{
    int clientW = MARGIN * 2 + currentDifficulty_->cols * CELL_SIZE;
    int clientH = HEADER_H + currentDifficulty_->rows * CELL_SIZE + MARGIN;

    RECT rect = {0, 0, clientW, clientH};
    AdjustWindowRect(&rect, GetWindowLong(hWnd, GWL_STYLE), FALSE);

    SetWindowPos(hWnd, nullptr,
        0, 0,
        rect.right - rect.left, rect.bottom - rect.top,
        SWP_NOMOVE | SWP_NOZORDER);
}

void MinesweeperGUI::updateTitle(HWND hWnd)
{
    const wchar_t* status = L"";
    switch (game_.getState()) {
    case GameState::READY:  status = L"";            break;
    case GameState::PLAYING:status = L"";            break;
    case GameState::WON:    status = L" — You Win!"; break;
    case GameState::LOST:   status = L" — Game Over"; break;
    }

    wchar_t title[128];
    swprintf(title, 128, L"Minesweeper — %s  (%dx%d, %d mines)%s",
        currentDifficulty_->name,
        currentDifficulty_->rows, currentDifficulty_->cols,
        currentDifficulty_->mines,
        status);
    SetWindowTextW(hWnd, title);
}

void MinesweeperGUI::redraw(HWND hWnd)
{
    InvalidateRect(hWnd, nullptr, FALSE);
    UpdateWindow(hWnd);
}

// ===========================================================================
//  DRAWING
// ===========================================================================

void MinesweeperGUI::onPaint(HWND hWnd)
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);

    // Use memory DC for double-buffering.
    HDC drawDC = hMemDC_ ? hMemDC_ : hdc;

    // --- Background ---
    RECT clientRect;
    GetClientRect(hWnd, &clientRect);
    FillRect(drawDC, &clientRect, hBrBg_);

    // --- Header ---
    drawHeader(drawDC);

    // --- Grid ---
    for (int r = 0; r < game_.getRows(); ++r) {
        for (int c = 0; c < game_.getCols(); ++c) {
            drawCell(drawDC, r, c);
        }
    }

    // --- Copy memory DC to screen ---
    if (hMemDC_) {
        BitBlt(hdc,
            ps.rcPaint.left, ps.rcPaint.top,
            ps.rcPaint.right - ps.rcPaint.left,
            ps.rcPaint.bottom - ps.rcPaint.top,
            hMemDC_,
            ps.rcPaint.left, ps.rcPaint.top,
            SRCCOPY);
    }

    EndPaint(hWnd, &ps);
}

// ---------------------------------------------------------------------------
//  Header  (mine counter | smiley | timer)
// ---------------------------------------------------------------------------

void MinesweeperGUI::drawHeader(HDC hdc)
{
    int centerX = MARGIN + currentDifficulty_->cols * CELL_SIZE / 2;
    int headerCenterY = HEADER_H / 2;

    // --- Mine counter (left side) ---
    drawLEDNumber(hdc, MARGIN + 4, headerCenterY - 16, game_.getRemainingMines(), 3);

    // --- Smiley (center) ---
    int smileyX = centerX - SMILEY_SIZE / 2;
    int smileyY = headerCenterY - SMILEY_SIZE / 2;

    smileyRect_ = {smileyX, smileyY, smileyX + SMILEY_SIZE, smileyY + SMILEY_SIZE};

    // Smiley background (sunken border)
    RECT bg = smileyRect_;
    InflateRect(&bg, 3, 3);
    DrawEdge(hdc, &bg, EDGE_SUNKEN, BF_RECT | BF_MIDDLE);

    drawSmiley(hdc, smileyX + SMILEY_SIZE / 2, smileyY + SMILEY_SIZE / 2);

    // --- Timer (right side) ---
    int timerX = MARGIN + currentDifficulty_->cols * CELL_SIZE - 4;
    drawLEDNumber(hdc, timerX - 80, headerCenterY - 16, elapsedSeconds_, 3);
}

// ---------------------------------------------------------------------------
//  Individual cell
// ---------------------------------------------------------------------------

void MinesweeperGUI::drawCell(HDC hdc, int row, int col)
{
    const Cell& cell = game_.getCell(row, col);

    int x = MARGIN + col * CELL_SIZE;
    int y = HEADER_H + row * CELL_SIZE;
    int w = CELL_SIZE - 1;   // Leave 1px gap between cells.
    int h = CELL_SIZE - 1;

    RECT cellRect = {x, y, x + w, y + h};

    if (cell.isRevealed) {
        // --- Revealed cell ---
        FillRect(hdc, &cellRect, hBrCellRevealed_);

        // Sunken border (use cached pen).
        HPEN penOld = (HPEN)SelectObject(hdc, hPenShadow_);
        MoveToEx(hdc, cellRect.left, cellRect.bottom - 1, nullptr);
        LineTo(hdc, cellRect.left, cellRect.top);
        LineTo(hdc, cellRect.right - 1, cellRect.top);
        SelectObject(hdc, penOld);

        if (cell.isMine) {
            // Exploded mine: red background.
            HBRUSH brRed = CreateSolidBrush(RGB(255, 0, 0));
            FillRect(hdc, &cellRect, brRed);
            DeleteObject(brRed);
            drawMine(hdc, x + w / 2, y + h / 2, true);
        } else if (cell.adjacentMines > 0) {
            // Number cell — draw digit in characteristic colour.
            static const COLORREF NUM_COLORS[9] = {
                RGB(0,0,0),       // 0 (unused)
                RGB(0, 0, 255),   // 1 blue
                RGB(0, 128, 0),   // 2 green
                RGB(255, 0, 0),   // 3 red
                RGB(0, 0, 128),   // 4 dark blue
                RGB(128, 0, 0),   // 5 dark red
                RGB(0, 128, 128), // 6 teal
                RGB(0, 0, 0),     // 7 black
                RGB(128,128,128), // 8 gray
            };

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, NUM_COLORS[cell.adjacentMines]);
            SelectObject(hdc, hFont_);

            wchar_t buf[2] = { static_cast<wchar_t>(L'0' + cell.adjacentMines), 0 };
            RECT numRect = cellRect;
            DrawTextW(hdc, buf, 1, &numRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        // Zero cells are just empty (already filled background).
    } else {
        // --- Unrevealed cell ---
        DrawEdge(hdc, &cellRect, EDGE_RAISED, BF_RECT | BF_MIDDLE);

        if (cell.isFlagged) {
            drawFlag(hdc, x + w / 2, y + h / 2);
        }

        // If game is lost, show mines on unrevealed cells too.
        if (game_.getState() == GameState::LOST && cell.isMine && !cell.isFlagged) {
            drawMine(hdc, x + w / 2, y + h / 2, false);
        }
        // If game is won, show flagged mines.
        if (game_.getState() == GameState::WON && cell.isMine) {
            drawFlag(hdc, x + w / 2, y + h / 2);
        }
    }
}

// ---------------------------------------------------------------------------
//  Smiley face
// ---------------------------------------------------------------------------

void MinesweeperGUI::drawSmiley(HDC hdc, int cx, int cy)
{
    int r = SMILEY_SIZE / 2 - 3;
    int eyeR = 3;
    int eyeY = cy - 5;
    int mouthY = cy + 4;

    // Face circle (yellow).
    HBRUSH brYellow = CreateSolidBrush(RGB(255, 255, 0));
    HPEN   penBlack = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HGDIOBJ oldBrush = SelectObject(hdc, brYellow);
    HGDIOBJ oldPen   = SelectObject(hdc, penBlack);

    Ellipse(hdc, cx - r, cy - r, cx + r, cy + r);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brYellow);

    GameState st = game_.getState();

    if (st == GameState::LOST) {
        // X eyes.
        SelectObject(hdc, penBlack);
        MoveToEx(hdc, cx - 6 - 3, eyeY - 3, nullptr);
        LineTo(hdc, cx - 6 + 3, eyeY + 3);
        MoveToEx(hdc, cx - 6 + 3, eyeY - 3, nullptr);
        LineTo(hdc, cx - 6 - 3, eyeY + 3);

        MoveToEx(hdc, cx + 6 - 3, eyeY - 3, nullptr);
        LineTo(hdc, cx + 6 + 3, eyeY + 3);
        MoveToEx(hdc, cx + 6 + 3, eyeY - 3, nullptr);
        LineTo(hdc, cx + 6 - 3, eyeY + 3);

        // Frown.
        Arc(hdc, cx - 7, mouthY - 3, cx + 7, mouthY + 8,
            cx + 7, mouthY + 2, cx - 7, mouthY + 2);
    } else if (st == GameState::WON) {
        // Sunglasses (cool face).
        SelectObject(hdc, penBlack);
        // Left lens
        Rectangle(hdc, cx - 9, eyeY - 5, cx - 2, eyeY + 4);
        // Right lens
        Rectangle(hdc, cx + 2, eyeY - 5, cx + 9, eyeY + 4);
        // Bridge
        MoveToEx(hdc, cx - 2, eyeY, nullptr);
        LineTo(hdc, cx + 2, eyeY);
        // Arms
        MoveToEx(hdc, cx - 9, eyeY, nullptr);
        LineTo(hdc, cx - 12, eyeY - 3);
        MoveToEx(hdc, cx + 9, eyeY, nullptr);
        LineTo(hdc, cx + 12, eyeY - 3);
        // Smile
        Arc(hdc, cx - 6, mouthY - 3, cx + 6, mouthY + 8,
            cx - 6, mouthY + 2, cx + 6, mouthY + 2);
    } else {
        // Normal face.
        // Eyes
        HBRUSH brBlack = CreateSolidBrush(RGB(0, 0, 0));
        SelectObject(hdc, brBlack);
        Ellipse(hdc, cx - 6 - eyeR, eyeY - eyeR, cx - 6 + eyeR, eyeY + eyeR);
        Ellipse(hdc, cx + 6 - eyeR, eyeY - eyeR, cx + 6 + eyeR, eyeY + eyeR);
        SelectObject(hdc, oldBrush);
        DeleteObject(brBlack);

        // Smile
        SelectObject(hdc, penBlack);
        Arc(hdc, cx - 5, mouthY - 4, cx + 5, mouthY + 6,
            cx - 5, mouthY + 1, cx + 5, mouthY + 1);
    }

    SelectObject(hdc, oldPen);
    DeleteObject(penBlack);
}

// ---------------------------------------------------------------------------
//  LED-style number display  (for mine counter and timer)
// ---------------------------------------------------------------------------

void MinesweeperGUI::drawLEDNumber(HDC hdc, int x, int y, int value, int digits)
{
    // Clamp to displayable range.
    int lo = -static_cast<int>(std::pow(10, digits - 1)) + 1;
    int hi = static_cast<int>(std::pow(10, digits)) - 1;
    if (value < lo) value = lo;
    if (value > hi) value = hi;

    wchar_t buf[8];
    bool negative = value < 0;
    int absVal = std::abs(value);

    // Build format string.
    if (negative) {
        swprintf(buf, 8, L"-%0*d", digits - 1, absVal);
    } else {
        swprintf(buf, 8, L"%0*d", digits, value);
    }

    // LED background.
    int charW = 22;
    int charH = 32;
    RECT ledRect = {x, y, x + digits * charW, y + charH};
    HBRUSH brBlack = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(hdc, &ledRect, brBlack);
    DeleteObject(brBlack);

    // LED text (red digital style).
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 50, 50));
    SelectObject(hdc, hFontLED_);

    RECT textRect = {x, y, x + digits * charW, y + charH};
    DrawTextW(hdc, buf, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// ---------------------------------------------------------------------------
//  Flag drawing  (red triangle on a pole)
// ---------------------------------------------------------------------------

void MinesweeperGUI::drawFlag(HDC hdc, int cx, int cy)
{
    HPEN penBlack = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HBRUSH brRed  = CreateSolidBrush(RGB(255, 0, 0));
    HGDIOBJ oldPen   = SelectObject(hdc, penBlack);
    HGDIOBJ oldBrush = SelectObject(hdc, brRed);

    // Pole (vertical line).
    MoveToEx(hdc, cx - 1, cy - 7, nullptr);
    LineTo(hdc, cx - 1, cy + 7);

    // Flag (triangle).
    POINT tri[3] = {
        {cx - 1, cy - 7},
        {cx + 7, cy - 4},
        {cx - 1, cy - 1}
    };
    Polygon(hdc, tri, 3);

    // Base.
    MoveToEx(hdc, cx - 4, cy + 7, nullptr);
    LineTo(hdc, cx + 2, cy + 7);

    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(penBlack);
    DeleteObject(brRed);
}

// ---------------------------------------------------------------------------
//  Mine drawing  (black circle with highlight)
// ---------------------------------------------------------------------------

void MinesweeperGUI::drawMine(HDC hdc, int cx, int cy, bool exploded)
{
    int r = 7;
    HBRUSH brBlack = CreateSolidBrush(RGB(0, 0, 0));
    HPEN penBlack  = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HGDIOBJ oldBrush = SelectObject(hdc, brBlack);
    HGDIOBJ oldPen   = SelectObject(hdc, penBlack);

    Ellipse(hdc, cx - r, cy - r, cx + r, cy + r);

    // White highlight (small arc in upper-left area).
    if (!exploded) {
        HPEN penWhite = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
        SelectObject(hdc, penWhite);
        Arc(hdc, cx - r + 1, cy - r + 1, cx + r - 1, cy + r - 1,
            cx + 2, cy - 4, cx - 4, cy + 1);
        DeleteObject(penWhite);
    }

    // Radial lines (spikes).
    SelectObject(hdc, penBlack);
    for (int i = 0; i < 4; ++i) {
        double angle = i * 3.14159 / 2 + 0.3;
        int dx = static_cast<int>(std::cos(angle) * (r + 2));
        int dy = static_cast<int>(std::sin(angle) * (r + 2));
        MoveToEx(hdc, cx, cy, nullptr);
        LineTo(hdc, cx + dx, cy + dy);
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brBlack);
    DeleteObject(penBlack);
}
