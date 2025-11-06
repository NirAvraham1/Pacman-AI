#pragma once
#include "Definitions.h"
#include <deque>
#include <utility>

class Ghost {
private:
    int row, col;

    // Cache for the last computed path (stores steps in a deque of (r,c))
    std::deque<std::pair<int, int>> cachedPathCells;

    // Last Pacman position for which the path was computed
    int lastPacmanRow = -1;
    int lastPacmanCol = -1;

public:
    Ghost(int r, int c) : row(r), col(c) {}

    int getRow() const { return row; }
    int getCol() const { return col; }
    void setPos(int r, int c) { row = r; col = c; }

    // Advance one step toward Pacman (A* on the grid + cache)
    void moveTowards(int pacmanRow, int pacmanCol, int maze[][100]);

private:
    // A* on the grid — search a full path and write it to outPath
    bool AStarGrid(int maze[][100],
        int sr, int sc,   // start row,col
        int tr, int tc,   // target row,col
        std::deque<std::pair<int, int>>& outPath);

    // Cell passability for ghost movement (also allows target cell)
    inline bool isPassable(int v) const {
        return v == SPACE || v == COIN || v == PACMAN;
    }
};
