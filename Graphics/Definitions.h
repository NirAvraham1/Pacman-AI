#pragma once
const int MSZ = 100;

const int SPACE = 0;
const int WALL = 1;
const int START = 2;
const int TARGET = 3;
const int BLACK = 4;
const int GRAY = 5;
const int PATH = 6;
const int WHITE = 7;
const int WHITE_TARGET = 8;
const int GRAY_TARGET = 9;
const double MAX_G = 10000;

const int PACMAN = 10;
const int GHOST = 11;
const int COIN = 12;

#define GHOST_SEARCH_DEPTH   30
#define COIN_SEARCH_DEPTH    30
#define FLEE_ENTER_DIST      35   // start fleeing when a ghost is within this Manhattan distance
#define FLEE_EXIT_DIST       12   // switch back to seeking when ghosts are at least this far
#define FLEE_COOLDOWN_STEPS   6   // minimum steps to remain in FLEE mode before reevaluating
#define FLEE_BFS_DEPTH       12   // search depth used by the smart flee BFS
