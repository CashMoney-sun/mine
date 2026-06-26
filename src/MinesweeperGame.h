#pragma once

#include <vector>
#include <random>
#include <cstdint>

/**
 * Represents the current state of the game.
 */
enum class GameState {
    READY,    // Game not yet started (first click not made)
    PLAYING,  // Game in progress
    WON,      // All non-mine cells revealed
    LOST      // A mine was hit
};

/**
 * Represents a single cell on the minesweeper board.
 */
struct Cell {
    bool isMine = false;
    bool isRevealed = false;
    bool isFlagged = false;
    int adjacentMines = 0;
};

/**
 * Core game logic for Minesweeper.
 *
 * Manages the board state, mine placement, cell revealing, and win/loss
 * detection.  Does NOT handle any GUI or rendering — pure logic only.
 */
class MinesweeperGame {
public:
    /**
     * Construct a game with the given board dimensions and mine count.
     * @param rows  Number of rows
     * @param cols  Number of columns
     * @param mines Number of mines to place
     */
    MinesweeperGame(int rows, int cols, int mines);

    /**
     * Reset the game to its initial state.  Mines are NOT placed yet —
     * they are generated on the first reveal to guarantee a safe first click.
     */
    void reset();

    /**
     * Place mines on the board, ensuring the cell at (safeRow, safeCol)
     * and its 8 neighbours are mine-free.
     * Called automatically on the first valid left-click.
     */
    void generateMines(int safeRow, int safeCol);

    /**
     * Reveal the cell at (row, col).
     * On the first call (state == READY), mines are generated first.
     * @return true if the player hit a mine (game over), false otherwise.
     */
    bool reveal(int row, int col);

    /**
     * Toggle the flag on the cell at (row, col).
     * Does nothing if the cell is already revealed or the game is over.
     */
    void toggleFlag(int row, int col);

    /**
     * Chord (auto-reveal neighbours) on a revealed number cell.
     * If the number of adjacent flags equals the cell's number,
     * reveal all non-flagged, non-revealed neighbours.
     * May result in hitting a mine.
     * @return true if a mine was hit, false otherwise.
     */
    bool chord(int row, int col);

    // --- Getters ---

    int getRows()          const { return rows_; }
    int getCols()          const { return cols_; }
    int getMineCount()     const { return mineCount_; }
    int getFlagCount()     const { return flagCount_; }
    int getRevealedCount() const { return revealedCount_; }
    GameState getState()   const { return state_; }

    /** Number of mines minus number of flags placed (can be negative). */
    int getRemainingMines() const { return mineCount_ - flagCount_; }

    /** Access a cell (read-only). */
    const Cell& getCell(int row, int col) const { return grid_[row][col]; }

    /** Total cells that are NOT mines. */
    int getSafeCellCount() const { return rows_ * cols_ - mineCount_; }

private:
    int countAdjacentMines(int row, int col);
    void revealAdjacent(int row, int col);

    int rows_, cols_, mineCount_;
    int flagCount_ = 0;
    int revealedCount_ = 0;
    GameState state_ = GameState::READY;
    std::vector<std::vector<Cell>> grid_;
    std::mt19937 rng_;
};
