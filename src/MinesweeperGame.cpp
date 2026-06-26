#include "MinesweeperGame.h"

#include <algorithm>
#include <chrono>
#include <queue>
#include <utility>

// ---------------------------------------------------------------------------
//  Construction
// ---------------------------------------------------------------------------

MinesweeperGame::MinesweeperGame(int rows, int cols, int mines)
    : rows_(rows)
    , cols_(cols)
    , mineCount_(mines)
{
    // Seed the RNG with a non-deterministic value.
    auto seed = static_cast<unsigned>(
        std::chrono::steady_clock::now().time_since_epoch().count());
    rng_.seed(seed);

    reset();
}

// ---------------------------------------------------------------------------
//  Reset
// ---------------------------------------------------------------------------

void MinesweeperGame::reset()
{
    state_        = GameState::READY;
    flagCount_    = 0;
    revealedCount_ = 0;

    grid_.clear();
    grid_.resize(rows_, std::vector<Cell>(cols_));
}

// ---------------------------------------------------------------------------
//  Mine generation  (safe first-click guarantee)
// ---------------------------------------------------------------------------

void MinesweeperGame::generateMines(int safeRow, int safeCol)
{
    // Collect all cells EXCEPT the safe cell and its 8 neighbours.
    std::vector<std::pair<int, int>> candidates;
    candidates.reserve(rows_ * cols_);

    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            if (std::abs(r - safeRow) <= 1 && std::abs(c - safeCol) <= 1) {
                continue; // Safe zone — skip.
            }
            candidates.emplace_back(r, c);
        }
    }

    // If there aren't enough candidate cells, clamp mine count.
    int minesToPlace = std::min(mineCount_, static_cast<int>(candidates.size()));

    // Fisher-Yates partial shuffle — pick the first minesToPlace entries.
    for (int i = 0; i < minesToPlace; ++i) {
        std::uniform_int_distribution<int> dist(i, static_cast<int>(candidates.size()) - 1);
        int swapIdx = dist(rng_);
        std::swap(candidates[i], candidates[swapIdx]);

        int r = candidates[i].first;
        int c = candidates[i].second;
        grid_[r][c].isMine = true;
    }

    // Pre-compute adjacent-mine counts for every cell.
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            if (grid_[r][c].isMine) {
                grid_[r][c].adjacentMines = -1; // Sentinel for mines.
            } else {
                grid_[r][c].adjacentMines = countAdjacentMines(r, c);
            }
        }
    }

    state_ = GameState::PLAYING;
}

// ---------------------------------------------------------------------------
//  Reveal a single cell
// ---------------------------------------------------------------------------

bool MinesweeperGame::reveal(int row, int col)
{
    if (row < 0 || row >= rows_ || col < 0 || col >= cols_) return false;
    if (state_ == GameState::WON || state_ == GameState::LOST) return false;

    const Cell& cell = grid_[row][col];
    if (cell.isRevealed || cell.isFlagged) return false;

    // First click?  Generate mines, guaranteeing safety.
    if (state_ == GameState::READY) {
        generateMines(row, col);
    }

    // Hit a mine?
    if (grid_[row][col].isMine) {
        state_ = GameState::LOST;
        // Reveal all mines when the game is lost.
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                if (grid_[r][c].isMine) {
                    grid_[r][c].isRevealed = true;
                }
            }
        }
        return true;
    }

    // Flood-fill if the cell has zero adjacent mines.
    revealAdjacent(row, col);

    // Check win condition: all safe cells revealed.
    if (revealedCount_ >= getSafeCellCount()) {
        state_ = GameState::WON;
        // Auto-flag remaining mines.
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                if (grid_[r][c].isMine && !grid_[r][c].isFlagged) {
                    grid_[r][c].isFlagged = true;
                    ++flagCount_;
                }
            }
        }
    }

    return false;
}

// ---------------------------------------------------------------------------
//  Toggle flag
// ---------------------------------------------------------------------------

void MinesweeperGame::toggleFlag(int row, int col)
{
    if (row < 0 || row >= rows_ || col < 0 || col >= cols_) return;
    if (state_ != GameState::READY && state_ != GameState::PLAYING) return;

    Cell& cell = grid_[row][col];
    if (cell.isRevealed) return;

    if (cell.isFlagged) {
        cell.isFlagged = false;
        --flagCount_;
    } else {
        cell.isFlagged = true;
        ++flagCount_;
    }
}

// ---------------------------------------------------------------------------
//  Chord  (reveal neighbours of a satisfied number cell)
// ---------------------------------------------------------------------------

bool MinesweeperGame::chord(int row, int col)
{
    if (row < 0 || row >= rows_ || col < 0 || col >= cols_) return false;
    if (state_ != GameState::PLAYING) return false;

    const Cell& cell = grid_[row][col];
    if (!cell.isRevealed || cell.adjacentMines <= 0) return false;

    // Count adjacent flags.
    int flagCnt = 0;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int nr = row + dr, nc = col + dc;
            if (nr < 0 || nr >= rows_ || nc < 0 || nc >= cols_) continue;
            if (grid_[nr][nc].isFlagged) ++flagCnt;
        }
    }

    if (flagCnt != cell.adjacentMines) return false;

    // Reveal all non-flagged neighbours.
    bool hitMine = false;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int nr = row + dr, nc = col + dc;
            if (nr < 0 || nr >= rows_ || nc < 0 || nc >= cols_) continue;
            if (grid_[nr][nc].isFlagged || grid_[nr][nc].isRevealed) continue;

            if (grid_[nr][nc].isMine) {
                hitMine = true;
                grid_[nr][nc].isRevealed = true;
            } else {
                revealAdjacent(nr, nc);
            }
        }
    }

    if (hitMine) {
        state_ = GameState::LOST;
        // Reveal all remaining mines.
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                if (grid_[r][c].isMine) {
                    grid_[r][c].isRevealed = true;
                }
            }
        }
        return true;
    }

    // Check win condition: all safe cells revealed through chording.
    if (revealedCount_ >= getSafeCellCount()) {
        state_ = GameState::WON;
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                if (grid_[r][c].isMine && !grid_[r][c].isFlagged) {
                    grid_[r][c].isFlagged = true;
                    ++flagCount_;
                }
            }
        }
    }

    return false;
}

// ---------------------------------------------------------------------------
//  Private helpers
// ---------------------------------------------------------------------------

int MinesweeperGame::countAdjacentMines(int row, int col)
{
    int count = 0;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int nr = row + dr, nc = col + dc;
            if (nr < 0 || nr >= rows_ || nc < 0 || nc >= cols_) continue;
            if (grid_[nr][nc].isMine) ++count;
        }
    }
    return count;
}

void MinesweeperGame::revealAdjacent(int row, int col)
{
    // BFS flood-fill for zero-adjacent-mine cells.
    std::queue<std::pair<int, int>> q;
    q.emplace(row, col);

    while (!q.empty()) {
        auto [r, c] = q.front();
        q.pop();

        Cell& cell = grid_[r][c];
        if (cell.isRevealed || cell.isFlagged || cell.isMine) continue;

        cell.isRevealed = true;
        ++revealedCount_;

        // If this cell has zero adjacent mines, expand to neighbours.
        if (cell.adjacentMines == 0) {
            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (dr == 0 && dc == 0) continue;
                    int nr = r + dr, nc = c + dc;
                    if (nr < 0 || nr >= rows_ || nc < 0 || nc >= cols_) continue;
                    if (!grid_[nr][nc].isRevealed && !grid_[nr][nc].isFlagged && !grid_[nr][nc].isMine) {
                        q.emplace(nr, nc);
                    }
                }
            }
        }
    }
}
