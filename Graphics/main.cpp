#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "glut.h"
#include <iostream>
#include <vector>
#include "Definitions.h"

#include "Pacman.h"
#include "Ghost.h"

using namespace std;

// ==================== window & board ====================
const int WIDTH = 800;
const int HEIGHT = 800;

double g_speedGame = 1.0;   
int    g_stepMsBase = 100;   
double g_accumMs = 0.0;   
int    g_lastMs = 0;     

Pacman* pacman;
std::vector<Ghost*> ghosts;

bool startBFS = false, startDFS = false, startUCS = false;
bool g_gameOver = false;

// ==================== Pacman stage-1 additions ====================
int maze[MSZ][MSZ] = { 0 };

struct Pos { int r, c; };
Pos pacmanPos;
Pos ghostPos[3];

// helpers
bool IsInside(int r, int c) { return r > 0 && r < MSZ - 1 && c > 0 && c < MSZ - 1; }
bool IsFreeCell(int r, int c) { return IsInside(r, c) && maze[r][c] == SPACE; }

bool FindAndReplaceFirst(int fromVal, int toVal, Pos* outPos = nullptr)
{
    for (int i = 1; i < MSZ - 1; ++i)
        for (int j = 1; j < MSZ - 1; ++j)
            if (maze[i][j] == fromVal)
            {
                maze[i][j] = toVal;
                if (outPos) { outPos->r = i; outPos->c = j; }
                return true;
            }
    return false;
}

Pos PlaceAtRandomFreeCell(int maxTries = 2000)
{
    for (int t = 0; t < maxTries; ++t)
    {
        int r = 1 + rand() % (MSZ - 2);
        int c = 1 + rand() % (MSZ - 2);
        if (IsFreeCell(r, c)) return { r, c };
    }
    // fallback
    for (int i = 1; i < MSZ - 1; ++i)
        for (int j = 1; j < MSZ - 1; ++j)
            if (IsFreeCell(i, j)) return { i, j };
    return { 1, 1 };
}

void ScatterCoins(int count)
{
    int placed = 0;
    int tries = 0;
    while (placed < count && tries < count * 20)
    {
        ++tries;
        int r = 1 + rand() % (MSZ - 2);
        int c = 1 + rand() % (MSZ - 2);
        if (maze[r][c] == SPACE) // don't overwrite walls/actors
        {
            maze[r][c] = COIN;
            ++placed;
        }
    }
}

void PlaceEntities()
{
    // 1) make START -> PACMAN  (InitMaze places START/TARGET)
    if (!FindAndReplaceFirst(START, PACMAN, &pacmanPos))
    {
        pacmanPos = PlaceAtRandomFreeCell();
        maze[pacmanPos.r][pacmanPos.c] = PACMAN;
    }

    // 2) make TARGET -> first COIN (recycle cell)
    Pos dummy;
    FindAndReplaceFirst(TARGET, COIN, &dummy);

    // 3) place 3 ghosts on free cells
    for (int k = 0; k < 3; ++k)
    {
        Pos p = PlaceAtRandomFreeCell();
        if (p.r == pacmanPos.r && p.c == pacmanPos.c)
        {
            --k; continue;
        }
        ghostPos[k] = p;
        maze[p.r][p.c] = GHOST;
    }

    // 4) scatter more coins
    ScatterCoins(MSZ * 3); // ~300 coins
}

// ==================== MAZE GEN (unchanged logic) ====================
void InitMaze()
{
    int i, j;

    // set frame
    for (i = 0; i < MSZ; i++)
    {
        maze[0][i] = WALL;
        maze[i][0] = WALL;
        maze[MSZ - 1][i] = WALL;
        maze[i][MSZ - 1] = WALL;
    }

    // setup walls
    for (i = 1; i < MSZ - 1; i++)
        for (j = 1; j < MSZ - 1; j++)
        {
            if (i % 2 == 0) // mostly WALLS
            {
                if (rand() % 100 < 75)
                    maze[i][j] = WALL;
                else
                    maze[i][j] = SPACE;
            }
            else // mostly SPACES
            {
                if (rand() % 100 < 85)
                    maze[i][j] = SPACE;
                else
                    maze[i][j] = WALL;
            }
        }

    maze[MSZ / 2][MSZ / 2] = START;
    maze[rand() % MSZ][rand() % MSZ] = TARGET;
}

// ==================== RENDER UPGRADE (NEW) ====================
struct Color { double r, g, b; };

// NOTE: all render colors prefixed with COL_ to avoid name clashes with enums like WHITE/BLACK
static const Color
COL_BLACK{ 0,0,0 },
COL_WALL_OUT{ 0,1,1 },
COL_WALL_IN{ 0.0,0.11,0.55 },
COL_PM_YELLOW{ 1.0,0.95,0.0 },
COL_GHOST_RED{ 1,0,0 }, COL_GHOST_PINK{ 1,0.72,1 }, COL_GHOST_CYAN{ 0,1,1 }, COL_GHOST_ORANGE{ 1,0.72,0.32 },
COL_WHITE{ 1,1,1 }, COL_GOLD{ 1.0,0.84,0.0 }, COL_FRIGHT{ 0.0,0.0,0.66 };

inline void setColor(const Color& c) { glColor3d(c.r, c.g, c.b); }

const double PI = 3.14159265358979323846;

void drawDisc(double cx, double cy, double r, int segs = 24) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(cx, cy);
    for (int i = 0; i <= segs; i++) {
        double a = 2.0 * PI * i / segs;
        glVertex2d(cx + r * cos(a), cy + r * sin(a));
    }
    glEnd();
}

void drawWallTile(int i, int j) {
    // fill
    setColor(COL_WALL_IN);
    glBegin(GL_QUADS);
    glVertex2d(j, i);
    glVertex2d(j, i + 1);
    glVertex2d(j + 1, i + 1);
    glVertex2d(j + 1, i);
    glEnd();

    // neon outline
    setColor(COL_WALL_OUT);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2d(j + 0.03, i + 0.03);
    glVertex2d(j + 0.03, i + 0.97);
    glVertex2d(j + 0.97, i + 0.97);
    glVertex2d(j + 0.97, i + 0.03);
    glEnd();
}

void drawPellet(int i, int j) {
    // bigger gold coin
    setColor(COL_GOLD);
    drawDisc(j + 0.5, i + 0.5, 0.18); // ??? 0.10

    // optional: thin white outline to pop on dark tiles
    glLineWidth(1.0f);
    setColor(COL_WHITE);
    glBegin(GL_LINE_LOOP);
    for (int k = 0; k < 28; ++k) {
        double a = 2.0 * PI * k / 28.0;
        glVertex2d(j + 0.5 + 0.18 * cos(a), i + 0.5 + 0.18 * sin(a));
    }
    glEnd();
}


void drawEnergizer(int i, int j, double phase) {
    setColor(COL_WHITE);
    double r = 0.22 + 0.02 * sin(phase * 6.28318);
    drawDisc(j + 0.5, i + 0.5, r);
}

void drawPacman(int i, int j, double phase) {
    setColor(COL_PM_YELLOW);
    drawDisc(j + 0.5, i + 0.5, 0.42);

    // mouth (black wedge), simple “pulsing”
    setColor(COL_BLACK);
    double mouth = 0.20 + 0.10 * fabs(sin(phase * 8.0));
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(j + 0.5, i + 0.5);
    for (int k = -8; k <= 8; k++) {
        double a = mouth * (double)k / 8.0;
        glVertex2d(j + 0.5 + 0.5 * cos(a), i + 0.5 + 0.5 * sin(a));
    }
    glEnd();
}

void drawGhost(int i, int j, int idx, bool frightened, double phase) {
    const Color& body = (idx == 0 ? COL_GHOST_RED : (idx == 1 ? COL_GHOST_PINK : (idx == 2 ? COL_GHOST_CYAN : COL_GHOST_ORANGE)));
    setColor(frightened ? COL_FRIGHT : body);

    // top half-circle
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(j + 0.5, i + 0.55);
    for (int s = 0; s <= 28; s++) {
        double a = PI * s / 28.0; // 0..?
        glVertex2d(j + 0.5 + 0.45 * cos(a), i + 0.55 + 0.45 * sin(a));
    }
    glEnd();
    // bottom body
    glBegin(GL_QUADS);
    glVertex2d(j + 0.05, i + 0.55);
    glVertex2d(j + 0.95, i + 0.55);
    glVertex2d(j + 0.95, i + 0.95);
    glVertex2d(j + 0.05, i + 0.95);
    glEnd();

    // eyes
    setColor(COL_WHITE);
    drawDisc(j + 0.35, i + 0.67, 0.09);
    drawDisc(j + 0.65, i + 0.67, 0.09);
    setColor(COL_BLACK);
    double px = 0.02 * sin(phase * 4.0);
    drawDisc(j + 0.35 + px, i + 0.67, 0.04);
    drawDisc(j + 0.65 + px, i + 0.67, 0.04);
}

// tiny helper: make some coins look like “energizers” visually (no logic change)
bool isCornerEnergizer(int i, int j) {
    return ((i == 1 && j == 1) ||
        (i == 1 && j == MSZ - 2) ||
        (i == MSZ - 2 && j == 1) ||
        (i == MSZ - 2 && j == MSZ - 2));
}

// animation time (render-only)
static double g_animT = 0.0;

// ==================== INIT / SHOW / GAME ====================
void InitMaze();

void init()
{
    srand((unsigned int)time(0));

    glClearColor(0, 0, 0, 1);         // arcade black
    glOrtho(0, MSZ, 0, MSZ, -1, 1);   // logical grid coords
    glDisable(GL_LINE_SMOOTH);        // crisp lines

    InitMaze();

    // --- Pacman stage-1: place actors & coins ---
    PlaceEntities();

    pacman = new Pacman(pacmanPos.r, pacmanPos.c);
    for (int i = 0; i < 3; i++) {
        ghosts.push_back(new Ghost(ghostPos[i].r, ghostPos[i].c));
    }
    g_lastMs = glutGet(GLUT_ELAPSED_TIME);

}

void ShowMaze()
{
    for (int i = 0; i < MSZ; i++)
        for (int j = 0; j < MSZ; j++)
        {
            switch (maze[i][j])
            {
            case WALL:
                drawWallTile(i, j);
                break;

            case SPACE:
                // background is already black
                break;

            case COIN:
                if (isCornerEnergizer(i, j)) drawEnergizer(i, j, g_animT);
                else                        drawPellet(i, j);
                break;

            case PACMAN:
                drawPacman(i, j, g_animT);
                break;

            case GHOST: {
                int idx = ((i * MSZ + j) % 4); // color variety if no per-ghost id
                bool frightened = false;     // hook for frightened render if you add logic
                drawGhost(i, j, idx, frightened, g_animT);
                break;
            }

            case START:
            case TARGET:
            case BLACK:
            case GRAY:
            case PATH:
            default:
                // no special render
                break;
            }
        }
}

#include <cstring> // ????? strlen

static void DrawBitmapString(float x, float y, const char* s, void* font)
{
    glRasterPos2f(x, y);
    for (const char* p = s; *p; ++p)
        glutBitmapCharacter(font, *p);
}

void DrawGameOver()
{
    const char* s = "GAME OVER";

    // keep the original anchor exactly as before
    const float ax = MSZ * 0.5f - 4.0f; // X from your old code
    const float ay = MSZ * 0.5f;        // Y from your old code

    // full-width black banner behind the text (doesn't change text position)
    glColor3f(0, 0, 0);
    glBegin(GL_QUADS);
    glVertex2f(0, ay - 2.0f);
    glVertex2f(MSZ, ay - 2.0f);
    glVertex2f(MSZ, ay + 4.0f);
    glVertex2f(0, ay + 4.0f);
    glEnd();

    // draw the text at the exact same raster position as before
    glColor3f(1, 1, 1);
    glRasterPos2f(ax, ay);
    for (const char* p = s; *p; ++p)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *p);
}



void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    ShowMaze();
    if (g_gameOver) DrawGameOver();
    glutSwapBuffers();
}

void idle()
{
    // ??? ??? ?????? ??????
    int now = glutGet(GLUT_ELAPSED_TIME);
    double dtMs = (g_lastMs == 0) ? 0.0 : double(now - g_lastMs);
    g_lastMs = now;

    // ???????? ???? (??/??????) ???? ???? (?? ???? ??????? ?????)
    g_animT += dtMs * 0.001; // ?????

    if (g_gameOver) {
        glutPostRedisplay();
        return;
    }

    // --- ??? ????: ?????? ??? ?????? ????? ??? ---
    g_accumMs += dtMs;
    double stepMs = g_stepMsBase / g_speedGame; // ???? ???? => ????? ??? ????
    while (g_accumMs >= stepMs) {
        // ??? ???? ???
        pacman->doStep(maze);
        for (auto g : ghosts) {
            g->moveTowards(pacman->getRow(), pacman->getCol(), maze);
        }
        g_accumMs -= stepMs;
    }

    glutPostRedisplay();
}

void keyboard(unsigned char key, int x, int y)
{
    switch (key)
    {
    case '+': // ???? ????
        g_speedGame *= 1.25;
        if (g_speedGame > 8.0) g_speedGame = 8.0; // ???? ???????
        std::cout << "Speed x" << g_speedGame << "\n";
        break;
    case '-': // ???? ????
        g_speedGame /= 1.25;
        if (g_speedGame < 0.2) g_speedGame = 0.2; // ???? ???????
        std::cout << "Speed x" << g_speedGame << "\n";
        break;
    default:
        break;
    }
}


int main(int argc, char* argv[])
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE);
    glutInitWindowSize(WIDTH, HEIGHT);
    glutInitWindowPosition(400, 100);
    glutCreateWindow("Pacman_NIR_AND_LIAD");

    glutDisplayFunc(display);
    glutIdleFunc(idle);
    glutKeyboardFunc(keyboard);

    init();

    glutMainLoop();

    return 0;
}