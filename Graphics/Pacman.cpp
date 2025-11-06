#include "Pacman.h"
#include "Definitions.h"
#include <queue>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <iostream>

extern bool g_gameOver; // global Game Over flag

// Directions: down, up, left, right
static int dr4[4] = { 1, -1, 0, 0 };
static int dc4[4] = { 0, 0, -1, 1 };

static inline int manhattan(int r1, int c1, int r2, int c2) {
    int dr = r1 - r2; if (dr < 0) dr = -dr;
    int dc = c1 - c2; if (dc < 0) dc = -dc;
    return dr + dc;
}

static inline bool inBounds(int r, int c) {
    return r >= 0 && r < MSZ && c >= 0 && c < MSZ;
}

struct NodeBFS {
    int r, c, depth;
    NodeBFS* parent;
    NodeBFS(int row, int col, int d, NodeBFS* p = nullptr)
        : r(row), c(col), depth(d), parent(p) {
    }
};

// Find nearest ghost within limited BFS depth
bool Pacman::findNearestGhost(int maze[][100], int maxDepth, int& outR, int& outC) {
    std::queue<NodeBFS*> q;
    bool visited[MSZ][MSZ] = { false };

    q.push(new NodeBFS(row, col, 0, nullptr));
    visited[row][col] = true;

    while (!q.empty()) {
        NodeBFS* cur = q.front(); q.pop();

        if (maze[cur->r][cur->c] == GHOST && !(cur->r == row && cur->c == col)) {
            outR = cur->r; outC = cur->c;
            while (!q.empty()) { delete q.front(); q.pop(); }
            delete cur;
            return true;
        }

        if (cur->depth < maxDepth) {
            for (int k = 0; k < 4; k++) {
                int nr = cur->r + dr4[k];
                int nc = cur->c + dc4[k];
                if (!inBounds(nr, nc)) continue;
                if (visited[nr][nc]) continue;
                if (maze[nr][nc] == SPACE || maze[nr][nc] == COIN || maze[nr][nc] == GHOST) {
                    visited[nr][nc] = true;
                    q.push(new NodeBFS(nr, nc, cur->depth + 1, cur));
                }
            }
        }
    }
    return false;
}

// Find nearest coin within limited BFS depth – returns the next step along the path
bool Pacman::findNearestCoin(int maze[][100], int maxDepth, int& nextR, int& nextC) {
    std::queue<NodeBFS*> q;
    bool visited[MSZ][MSZ] = { false };

    q.push(new NodeBFS(row, col, 0, nullptr));
    visited[row][col] = true;

    NodeBFS* target = nullptr;

    while (!q.empty()) {
        NodeBFS* cur = q.front(); q.pop();

        if (maze[cur->r][cur->c] == COIN) {
            target = cur;
            break; // first coin found by BFS = closest
        }

        if (cur->depth < maxDepth) {
            for (int k = 0; k < 4; k++) {
                int nr = cur->r + dr4[k];
                int nc = cur->c + dc4[k];
                if (!inBounds(nr, nc)) continue;
                if (visited[nr][nc]) continue;
                if (maze[nr][nc] == SPACE || maze[nr][nc] == COIN) {
                    visited[nr][nc] = true;
                    q.push(new NodeBFS(nr, nc, cur->depth + 1, cur));
                }
            }
        }
    }

    if (!target) return false;

    // Reconstruct the path up to the first step after Pacman's position
    NodeBFS* step = target;
    while (step->parent && !(step->parent->r == row && step->parent->c == col)) {
        step = step->parent;
    }

    nextR = step->r;
    nextC = step->c;
    return true;
}

// Greedy step increasing distance from nearest ghost (with anti-backtracking)
void Pacman::stepAwayFrom(int ghostR, int ghostC, int maze[][100]) {
    static int prevR = -1, prevC = -1; // remember previous step

    int bestR = row, bestC = col;
    double bestDist = -1.0;

    for (int k = 0; k < 4; k++) {
        int nr = row + dr4[k], nc = col + dc4[k];
        if (!inBounds(nr, nc)) continue;
        if (maze[nr][nc] == SPACE || maze[nr][nc] == COIN) {
            double d = std::abs(nr - ghostR) + std::abs(nc - ghostC);
            if (d > bestDist) { bestDist = d; bestR = nr; bestC = nc; }
        }
    }

    // Try to avoid stepping back if there's an almost-equal alternative
    if (bestR == prevR && bestC == prevC) {
        for (int k = 0; k < 4; k++) {
            int nr = row + dr4[k], nc = col + dc4[k];
            if (!inBounds(nr, nc)) continue;
            if (nr == prevR && nc == prevC) continue;
            if (maze[nr][nc] == SPACE || maze[nr][nc] == COIN) {
                double d = std::abs(nr - ghostR) + std::abs(nc - ghostC);
                if (d >= bestDist - 0.001) {
                    bestR = nr; bestC = nc; bestDist = d;
                    break;
                }
            }
        }
    }

    if (bestR != row || bestC != col) {
        if (maze[bestR][bestC] == GHOST) {
            g_gameOver = true;
            std::cout << "[GAME OVER] Pacman eaten at (" << bestR << "," << bestC << ")\n";
            return;
        }

        bool hadCoin = (maze[bestR][bestC] == COIN);

        int fromR = row, fromC = col;
        maze[row][col] = SPACE;
        prevR = row; prevC = col;
        row = bestR; col = bestC;
        maze[row][col] = PACMAN;

        std::cout << "[MOVE] Pacman: (" << fromR << "," << fromC << ") -> (" << row << "," << col << ")\n";
        if (hadCoin) {
            std::cout << "[COIN] Pacman picked a coin at (" << row << "," << col << ")\n";
        }
    }
}

// Remove coins that are unreachable from (sr,sc).
// Returns: how many coins were removed.
static int pruneUnreachableCoins(int maze[][100], int sr, int sc) {
    bool vis[MSZ][MSZ] = { false };
    std::queue<std::pair<int, int>> q;

    auto passable = [&](int v) { return v == SPACE || v == COIN || v == PACMAN; };

    q.push({ sr, sc });
    vis[sr][sc] = true;

    while (!q.empty()) {
        auto cur = q.front(); q.pop();
        int r = cur.first, c = cur.second;
        for (int k = 0; k < 4; k++) {
            int nr = r + dr4[k], nc = c + dc4[k];
            if (nr <= 0 || nr >= MSZ - 1 || nc <= 0 || nc >= MSZ - 1) continue;
            if (vis[nr][nc]) continue;
            if (!passable(maze[nr][nc])) continue;
            vis[nr][nc] = true;
            q.push({ nr,nc });
        }
    }

    int removed = 0;
    for (int r = 1; r < MSZ - 1; r++)
        for (int c = 1; c < MSZ - 1; c++)
            if (maze[r][c] == COIN && !vis[r][c]) { // coin in a sealed pocket
                maze[r][c] = SPACE; // prune it
                ++removed;
            }
    if (removed > 0)
        std::cout << "[PRUNE] Removed " << removed << " unreachable coin(s)\n";
    return removed;
}


// Single step – hysteresis between FLEE ↔ SEEK + limited-depth smart fleeing
void Pacman::doStep(int maze[][100]) {
    enum Mode { SEEK, FLEE };
    static Mode mode = SEEK;
    static int fleeCooldown = 0;

    // Search for a nearby ghost within limited range
    int ghostR = 0, ghostC = 0;
    bool ghostFound = findNearestGhost(maze, GHOST_SEARCH_DEPTH, ghostR, ghostC);
    int ghostDist = ghostFound ? (std::abs(ghostR - row) + std::abs(ghostC - col)) : 1e9;

    // Update mode using hysteresis
    if (mode == SEEK) {
        if (ghostFound && ghostDist <= FLEE_ENTER_DIST) {
            mode = FLEE;
            fleeCooldown = FLEE_COOLDOWN_STEPS;
        }
    }
    else { // FLEE
        if (fleeCooldown > 0) fleeCooldown--;
        if ((!ghostFound || ghostDist >= FLEE_EXIT_DIST) && fleeCooldown == 0) {
            mode = SEEK;
        }
    }

    // ===== FLEE mode =====
    if (mode == FLEE) {
        std::vector<std::pair<int, int>> ghostsPos;
        for (int r = 1; r < MSZ - 1; ++r)
            for (int c = 1; c < MSZ - 1; ++c)
                if (maze[r][c] == GHOST) ghostsPos.push_back({ r, c });

        bool moved = false;
        if (!ghostsPos.empty()) {
            struct NodeF { int r, c, depth, pr, pc, fr, fc; };
            bool visited[MSZ][MSZ] = { false };
            std::queue<NodeF> q;

            visited[row][col] = true;
            q.push({ row, col, 0, -1, -1, -1, -1 }); // fr/fc = -1,-1 at root

            struct Cand { int scoreMinDist; int depth; int fr, fc; int r, c; };
            Cand best = { -1,-1,-1,-1,-1,-1 };
            Cand alt = { -1,-1,-1,-1,-1,-1 };

            auto minGhostDist = [&](int rr, int cc)->int {
                int md = 1e9;
                for (auto& g : ghostsPos) {
                    int d = manhattan(rr, cc, g.first, g.second);
                    if (d < md) md = d;
                }
                return md;
                };

            while (!q.empty()) {
                NodeF cur = q.front(); q.pop();

                int md = minGhostDist(cur.r, cur.c);
                int fr = cur.fr, fc = cur.fc;
                if (fr == -1 && fc == -1) { fr = cur.r; fc = cur.c; }

                auto pushCand = [&](Cand& dst) {
                    if (md > dst.scoreMinDist ||
                        (md == dst.scoreMinDist && cur.depth > dst.depth)) {
                        dst = { md, cur.depth, fr, fc, cur.r, cur.c };
                    }
                    };
                pushCand(best);
                if (!(best.fr == fr && best.fc == fc)) pushCand(alt);

                if (cur.depth == FLEE_BFS_DEPTH) continue;

                for (int k = 0; k < 4; k++) {
                    int nr = cur.r + dr4[k], nc = cur.c + dc4[k];
                    if (!inBounds(nr, nc)) continue;
                    if (visited[nr][nc]) continue;
                    if (!(maze[nr][nc] == SPACE || maze[nr][nc] == COIN)) continue;

                    NodeF nxt;
                    nxt.r = nr; nxt.c = nc;
                    nxt.depth = cur.depth + 1;
                    nxt.pr = cur.r; nxt.pc = cur.c;
                    if (cur.pr == -1 && cur.pc == -1) { nxt.fr = nr; nxt.fc = nc; }
                    else { nxt.fr = cur.fr; nxt.fc = cur.fc; }

                    visited[nr][nc] = true;
                    q.push(nxt);
                }
            }

            if (best.scoreMinDist >= 0) {
                static int prevStepR = -1, prevStepC = -1;
                int stepR = best.fr, stepC = best.fc;
                if (stepR == prevStepR && stepC == prevStepC && alt.scoreMinDist >= 0) {
                    if (alt.scoreMinDist >= best.scoreMinDist) {
                        stepR = alt.fr; stepC = alt.fc;
                    }
                }

                if (maze[stepR][stepC] == GHOST) {
                    g_gameOver = true;
                    std::cout << "[GAME OVER] Pacman eaten at (" << stepR << "," << stepC << ")\n";
                    return;
                }

                bool hadCoin = (maze[stepR][stepC] == COIN);

                int fromR = row, fromC = col;
                if (maze[stepR][stepC] == SPACE || maze[stepR][stepC] == COIN) {
                    maze[row][col] = SPACE;
                    row = stepR; col = stepC;
                    maze[row][col] = PACMAN;
                    prevStepR = row; prevStepC = col;

                    std::cout << "[MOVE] Pacman: (" << fromR << "," << fromC << ") -> (" << row << "," << col << ")\n";
                    if (hadCoin) {
                        std::cout << "[COIN] Pacman picked a coin at (" << row << "," << col << ")\n";
                    }
                    moved = true;
                }
            }
        }

        if (!moved) {
            stepAwayFrom(ghostR, ghostC, maze);
        }
        return;
    }

    // ===== SEEK mode =====
    int nextR, nextC;
    if (findNearestCoin(maze, COIN_SEARCH_DEPTH, nextR, nextC)) {

        int distAfterStep = ghostFound ? (std::abs(nextR - ghostR) + std::abs(nextC - ghostC)) : 9999;
        if (ghostFound && distAfterStep <= (FLEE_ENTER_DIST - 1)) {
            stepAwayFrom(ghostR, ghostC, maze);
            return;
        }

        if (maze[nextR][nextC] == GHOST) {
            g_gameOver = true;
            std::cout << "[GAME OVER] Pacman eaten at (" << nextR << "," << nextC << ")\n";
            return;
        }

        bool hadCoin = (maze[nextR][nextC] == COIN);

        int fromR = row, fromC = col;
        maze[row][col] = SPACE;
        row = nextR; col = nextC;
        maze[row][col] = PACMAN;

        std::cout << "[MOVE] Pacman: (" << fromR << "," << fromC << ") -> (" << row << "," << col << ")\n";
        if (hadCoin) {
            std::cout << "[COIN] Pacman picked a coin at (" << row << "," << col << ")\n";
        }
    }
    else {
        // Fallback – increased search depth
        if (findNearestCoin(maze, COIN_SEARCH_DEPTH + 15, nextR, nextC)) {

            int distAfterStep = ghostFound ? (std::abs(nextR - ghostR) + std::abs(nextC - ghostC)) : 9999;
            if (ghostFound && distAfterStep <= (FLEE_ENTER_DIST - 1)) {
                stepAwayFrom(ghostR, ghostC, maze);
                return;
            }

            if (maze[nextR][nextC] == GHOST) {
                g_gameOver = true;
                std::cout << "[GAME OVER] Pacman eaten at (" << nextR << "," << nextC << ")\n";
                return;
            }

            bool hadCoin = (maze[nextR][nextC] == COIN);

            int fromR = row, fromC = col;
            maze[row][col] = SPACE;
            row = nextR; col = nextC;
            maze[row][col] = PACMAN;

            std::cout << "[MOVE] Pacman: (" << fromR << "," << fromC << ") -> (" << row << "," << col << ")\n";
            if (hadCoin) {
                std::cout << "[COIN] Pacman picked a coin at (" << row << "," << col << ")\n";
            }
        }
        else {
            // *** NEW ***: prune unreachable coins and retry before random fallback
            int removed = pruneUnreachableCoins(maze, row, col);

            int nextR2, nextC2;
            if (removed > 0 && findNearestCoin(maze, COIN_SEARCH_DEPTH, nextR2, nextC2)) {

                int distAfterStep = ghostFound ? (std::abs(nextR2 - ghostR) + std::abs(nextC2 - ghostC)) : 9999;
                if (ghostFound && distAfterStep <= (FLEE_ENTER_DIST - 1)) {
                    stepAwayFrom(ghostR, ghostC, maze);
                    return;
                }

                if (maze[nextR2][nextC2] == GHOST) {
                    g_gameOver = true;
                    std::cout << "[GAME OVER] Pacman eaten at (" << nextR2 << "," << nextC2 << ")\n";
                    return;
                }

                bool hadCoin2 = (maze[nextR2][nextC2] == COIN);

                int fromR = row, fromC = col;
                maze[row][col] = SPACE;
                row = nextR2; col = nextC2;
                maze[row][col] = PACMAN;

                std::cout << "[MOVE] Pacman: (" << fromR << "," << fromC << ") -> (" << row << "," << col << ")\n";
                if (hadCoin2) {
                    std::cout << "[COIN] Pacman picked a coin at (" << row << "," << col << ")\n";
                }
                return; // moved after prune; no random step needed
            }

            // Fallback – random legal step (with safety guard and bounds)
            for (int tries = 0; tries < 4; ++tries) {
                int k = rand() % 4;
                int nr = row + dr4[k], nc = col + dc4[k];
                if (!inBounds(nr, nc)) continue;

                if (maze[nr][nc] == GHOST) {
                    g_gameOver = true;
                    std::cout << "[GAME OVER] Pacman eaten at (" << nr << "," << nc << ")\n";
                    return;
                }

                int distAfterStep2 = ghostFound ? (std::abs(nr - ghostR) + std::abs(nc - ghostC)) : 9999;
                if (ghostFound && distAfterStep2 <= (FLEE_ENTER_DIST - 1)) continue;

                if (maze[nr][nc] == SPACE || maze[nr][nc] == COIN) {
                    bool hadCoin = (maze[nr][nc] == COIN);

                    int fromR = row, fromC = col;
                    maze[row][col] = SPACE;
                    row = nr; col = nc;
                    maze[row][col] = PACMAN;

                    std::cout << "[MOVE] Pacman: (" << fromR << "," << fromC << ") -> (" << row << "," << col << ")\n";
                    if (hadCoin) {
                        std::cout << "[COIN] Pacman picked a coin at (" << row << "," << col << ")\n";
                    }
                    break;
                }
            }
            // If still no move, stay in place this turn
        }
    }
}

