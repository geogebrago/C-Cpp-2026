#ifndef WUZIQI_H
#define WUZIQI_H
#include <ctime>
#include <random>
using namespace std;
const int timeLimit = 5000;
#define EMPTY -1
#define BLACK 0
#define WHITE 1
const double defense = 1.05;
const int bdsz = 15;
const double infScore = 1e12;
const double winScore = 1e10;
const int maxDepth = 10;
const int maxMoves = 16;
extern int bd[bdsz][bdsz];
extern int nearnum[bdsz][bdsz];
extern mt19937 gen;
extern unsigned long long zobrist[2][bdsz][bdsz];
extern unsigned long long zKey;
extern unsigned long long sideKey[2];
const int TT_SIZE=1<<18;
const int TT_EXACT=0;
const int TT_LOWER=1;
const int TT_UPPER=2;
struct TTEntry
{
    unsigned long long key;
    int depth;
    int flag;
    double value;
    int bestR,bestC;
};
extern TTEntry tt[TT_SIZE];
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
void init_zobrist();
void clear_tt();
#endif