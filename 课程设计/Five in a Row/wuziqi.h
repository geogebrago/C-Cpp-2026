#ifndef WUZIQI_H
#define WUZIQI_H
#include <ctime>
using namespace std;
const int timeLimit = 5000;
#define EMPTY -1
#define BLACK 0
#define WHITE 1
const double defense = 1.05;
const int bdsz = 15;
const double infScore = 1e12;
const double winScore = 1e10;
const int maxDepth = 12;
const int maxMoves = 16;
extern int bd[bdsz][bdsz];
extern int nearnum[bdsz][bdsz];
extern double score[2];
extern int dr[4];
extern int dc[4];
extern double lScore[4][bdsz][bdsz][2];
extern int alivest;
struct Move { int r, c; double score; };
inline long long nodes = 0;
inline bool timeUp = false;
inline clock_t startClock = 0;
inline int limitMs = timeLimit;
bool in(int x, int y);
bool win(int r, int c);
#endif
