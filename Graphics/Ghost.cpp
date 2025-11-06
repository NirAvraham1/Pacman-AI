#include "Ghost.h"
#include "Definitions.h"
#include <queue>
#include <vector>
#include <deque>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

extern bool g_gameOver;

// Manhattan metric — distances in 4-neighborhood
static inline int manhattan(int r1, int c1, int r2, int c2) {
    int dr = r1 - r2; if (dr < 0) dr = -dr;
    int dc = c1 - c2; if (dc < 0) dc = -dc;
    return dr + dc;
}

bool Ghost::AStarGrid(int maze[][100],
    int sr, int sc,
    int tr, int tc,
    std::deque<std::pair<int, int>>& outPath)
{
    const int N = 100;
    static const int dr[4] = { 1, -1, 0, 0 };
    static const int dc[4] = { 0, 0, 1, -1 };

    if (tr <= 0 || tr >= N - 1 || tc <= 0 || tc >= N - 1) return false;

    double g[100][100];
    bool closed[100][100] = { false };
    std::pair<int, int> parent[100][100];

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            g[i][j] = 1e9;
            parent[i][j] = { -1, -1 };
        }

    struct Q { int r, c; double f; };
    struct Cmp { bool operator()(const Q& a, const Q& b) const { return a.f > b.f; } };
    std::priority_queue<Q, std::vector<Q>, Cmp> pq;

    // Note: we don't block "passable" check on the start tile (which is GHOST)
    g[sr][sc] = 0.0;
    pq.push({ sr, sc, (double)manhattan(sr, sc, tr, tc) });

    while (!pq.empty()) {
        Q cur = pq.top(); pq.pop();
        int r = cur.r, c = cur.c;
        if (closed[r][c]) continue;
        closed[r][c] = true;

        if (r == tr && c == tc) {
            // Reconstruct path
            std::vector<std::pair<int, int>> tmp;
            int cr = r, cc = c;
            while (cr != -1) {
                tmp.push_back({ cr, cc });
                auto p = parent[cr][cc];
                cr = p.first; cc = p.second;
            }
            std::reverse(tmp.begin(), tmp.end());
            outPath.clear();
            for (auto& step : tmp) outPath.push_back(step);
            return true;
        }

        for (int k = 0; k < 4; ++k) {
            int nr = r + dr[k];
            int nc = c + dc[k];

            if (nr <= 0 || nr >= N - 1 || nc <= 0 || nc >= N - 1) continue;

            // Don't traverse into another ghost
            if (maze[nr][nc] == GHOST) continue;

            // Allowed to move over SPACE / COIN / or into PACMAN
            if (!(maze[nr][nc] == SPACE || maze[nr][nc] == COIN || maze[nr][nc] == PACMAN))
                continue;

            double ng = g[r][c] + 1.0;
            if (ng < g[nr][nc]) {
                g[nr][nc] = ng;
                parent[nr][nc] = { r, c };
                double f = ng + (double)manhattan(nr, nc, tr, tc);
                pq.push({ nr, nc, f });
            }
        }
    }

    return false;
}

void Ghost::moveTowards(int pacmanRow, int pacmanCol, int maze[][100])
{
    // If already on Pacman — Game Over
    if (row == pacmanRow && col == pacmanCol) {
        g_gameOver = true;
        std::cout << "[GHOST] ate Pacman at (" << row << "," << col << ")\n";
        return;
    }

    bool needRecompute = false;

    // Did Pacman position change significantly?
    if (lastPacmanRow != pacmanRow || lastPacmanCol != pacmanCol) {
        int d = manhattan(lastPacmanRow, lastPacmanCol, pacmanRow, pacmanCol);
        if (d > 2) needRecompute = true;
    }

    // No cached path?
    if (cachedPathCells.empty()) needRecompute = true;

    // Next step in cache got blocked?
    if (!cachedPathCells.empty()) {
        if (cachedPathCells.size() <= 1) {
            needRecompute = true;
        }
        else {
            auto nextStep = *(++cachedPathCells.begin());
            int nr = nextStep.first, nc = nextStep.second;
            if (!(maze[nr][nc] == SPACE || maze[nr][nc] == COIN || maze[nr][nc] == PACMAN))
                needRecompute = true;
        }
    }

    // Recompute path if needed
    if (needRecompute) {
        cachedPathCells.clear();
        if (AStarGrid(maze, row, col, pacmanRow, pacmanCol, cachedPathCells)) {
            lastPacmanRow = pacmanRow;
            lastPacmanCol = pacmanCol;
        }
        else {
            // No path — simple random fallback move
            static const int dr[4] = { 1,-1,0,0 };
            static const int dc[4] = { 0,0,1,-1 };
            for (int tries = 0; tries < 4; ++tries) {
                int k = rand() % 4;
                int nr = row + dr[k], nc = col + dc[k];
                if (nr <= 0 || nr >= 99 || nc <= 0 || nc >= 99) continue;

                // If the target cell is Pacman -> Game Over
                if (maze[nr][nc] == PACMAN) {
                    int fromR = row, fromC = col;
                    if (maze[row][col] == GHOST) maze[row][col] = SPACE;
                    row = nr; col = nc;
                    maze[row][col] = GHOST;
                    g_gameOver = true;
                    std::cout << "[GHOST] move: (" << fromR << "," << fromC << ") -> ("
                        << row << "," << col << ")\n";
                    std::cout << "[GHOST] ate Pacman at (" << row << "," << col << ")\n";
                    return;
                }

                if (maze[nr][nc] == SPACE || maze[nr][nc] == COIN) {
                    int fromR = row, fromC = col;
                    if (maze[row][col] == GHOST) maze[row][col] = SPACE;
                    row = nr; col = nc;
                    maze[row][col] = GHOST;
                    std::cout << "[GHOST] move: (" << fromR << "," << fromC << ") -> ("
                        << row << "," << col << ")\n";
                    return;
                }
            }
            return;
        }
    }

    // Follow cached path — take a single step
    if (cachedPathCells.size() > 1) {
        auto it = cachedPathCells.begin();
        ++it; // step to the next cell after current position in the cached path
        int newR = it->first, newC = it->second;

        // If the next step is onto Pacman -> Game Over
        if (maze[newR][newC] == PACMAN) {
            int fromR = row, fromC = col;
            if (maze[row][col] == GHOST) maze[row][col] = SPACE;
            row = newR; col = newC;
            maze[row][col] = GHOST;
            g_gameOver = true;
            std::cout << "[GHOST] move: (" << fromR << "," << fromC << ") -> ("
                << row << "," << col << ")\n";
            std::cout << "[GHOST] ate Pacman at (" << row << "," << col << ")\n";
            cachedPathCells.clear();
            return;
        }

        if (maze[row][col] == GHOST) maze[row][col] = SPACE;

        if (maze[newR][newC] == SPACE || maze[newR][newC] == COIN || maze[newR][newC] == PACMAN) {
            int fromR = row, fromC = col;
            row = newR; col = newC;
            maze[row][col] = GHOST;
            std::cout << "[GHOST] move: (" << fromR << "," << fromC << ") -> ("
                << row << "," << col << ")\n";
        }

        // Remove the current position from the path (advance)
        cachedPathCells.pop_front();
    }
}
