#ifndef CCPP2026_WAY_H
#define CCPP2026_WAY_H
#include <algorithm>
#include <vector>
#include "estimate.h"
using namespace std;
bool moveCompare(const Move &a, const Move &b)
{
    return a.score > b.score;
}
vector<Move> generateMoves()
{
    vector<Move> moves;
    if (alivest==0)
    {
        moves.push_back({bdsz/2,bdsz/2,0});
        return moves;
    }
    for (int i=0;i<bdsz;i++)
        for (int j=0;j<bdsz;j++)
            if (nearnum[i][j]>0&&bd[i][j]==EMPTY)
                moves.push_back({i,j,0});
    if (moves.empty())
    {
        for (int i=0;i<bdsz;i++)
            for (int j=0;j<bdsz;j++)
                if (bd[i][j]==EMPTY)
                    moves.push_back({i,j,0});
    }
    return moves;
}
int pointValue(int r, int c, int player)
{
    int value = 0;
    for (int d=0; d<4; ++d)
    {
        int count = 1;
        int open = 0;
        for (int direction : {-1, 1})
        {
            for (int k=1; k<=4; ++k)
            {
                int nr = r + direction * k * dr[d];
                int nc = c + direction * k * dc[d];
                if (!in(nr,nc) || bd[nr][nc] != player)
                {
                    if (in(nr,nc) && bd[nr][nc] == EMPTY)
                        ++open;
                    break;
                }
                ++count;
            }
        }
        value += picscore(count, open);
    }
    return value;
}
void ordMoves(vector<Move>& moves, int player)
{
    int opponent = player == BLACK ? WHITE : BLACK;
    for (Move& move : moves)
    {
        move.score = max(static_cast<double>(pointValue(move.r, move.c, player)),
                              pointValue(move.r, move.c, opponent) * defense);
    }
    sort(moves.begin(), moves.end(), moveCompare);
}
int widthAt(int ply)
{
    if (ply <= 1) return 24;
    if (ply == 2) return 22;
    if (ply == 3) return 20;
    if (ply == 4) return 18;
    return 6;
}
#endif
