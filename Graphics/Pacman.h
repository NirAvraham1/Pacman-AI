#pragma once
#include "Definitions.h"

class Pacman {
private:
    int row, col;

public:
    Pacman(int r, int c) : row(r), col(c) {}

    int getRow() const { return row; }
    int getCol() const { return col; }
    void setPos(int r, int c) { row = r; col = c; }

    // הפונקציה הראשית – פקמן מבצע צעד אחד
    void doStep(int maze[][100]);

private:
    // חיפוש BFS מוגבל לרוחות
    bool findNearestGhost(int maze[][100], int maxDepth, int& outR, int& outC);

    // חיפוש BFS מוגבל למטבעות
    bool findNearestCoin(int maze[][100], int maxDepth, int& nextR, int& nextC);

    // תנועה בכיוון מנוגד לרוח הקרובה
    void stepAwayFrom(int ghostR, int ghostC, int maze[][100]);
};
