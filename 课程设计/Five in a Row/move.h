#ifndef CCPP2026_MOVE_H
#define CCPP2026_MOVE_H
#include <algorithm>
#include "estimate.h"
#include "wuziqi.h"
using namespace std;
void undo(int r,int c)
{
    --alivest;
    bd[r][c]=EMPTY;
    for (int i=max(0,r-2);i<=min(bdsz-1,r+2);++i)
        for (int j=max(0,c-2);j<=min(bdsz-1,c+2);++j)
            --nearnum[i][j];
    refreshl(r, c);
}
void domove(int r,int c,int player)
{
    ++alivest;
    bd[r][c]=player;
    for (int i=max(0,r-2);i<=min(bdsz-1,r+2);++i)
        for (int j=max(0,c-2);j<=min(bdsz-1,c+2);++j)
            ++nearnum[i][j];
    refreshl(r, c);
}
#endif
