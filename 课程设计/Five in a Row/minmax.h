#ifndef CCPP2026_MINMAX_H
#define CCPP2026_MINMAX_H
#include <vector>
#include "estimate.h"
#include "move.h"
#include "way.h"
#include "wuziqi.h"
using namespace std;
double minmax(int player, int depth, double alpha, double beta, int ply)
{
    ++nodes;

    if (timeUp)
        return evaluatebd();
    if (depth <= 0)
        return evaluatebd();
    unsigned long long key=zKey^sideKey[player];
    TTEntry &e=tt[key&(TT_SIZE-1)];
    if (e.key==key&&e.depth>0&&e.depth>=depth)
    {
        if (e.flag==TT_EXACT)
            return e.value;
        if (e.flag==TT_LOWER&&e.value>=beta)
            return e.value;
        if (e.flag==TT_UPPER&&e.value<=alpha)
            return e.value;
    }
    vector<Move> moves = generateMoves();
    if (moves.empty())
        return evaluatebd();
    ordMoves(moves, player);
    if (e.key==key&&e.depth>0&&e.bestR>=0)
    {
        for (size_t i=0;i<moves.size();++i)
            if (moves[i].r==e.bestR&&moves[i].c==e.bestC)
            {
                swap(moves[0],moves[i]);
                break;
            }
    }
    int width = widthAt(ply);
    if ((int)moves.size() > width)
        moves.resize(width);
    const bool isMax = (player == BLACK);
    double alphaOrig=alpha;
    double betaOrig=beta;
    double best = isMax ? -infScore : infScore;
    int bestR=-1,bestC=-1;
    for (size_t i = 0; i < moves.size(); ++i)
    {
        const int r = moves[i].r, c = moves[i].c;
        domove(r, c, player);
        double val;
        if (win(r, c))
        {
            val = isMax ? (winScore + depth) : -(winScore + depth);
        }
        else
        {
            val = minmax(1 - player, depth - 1, alpha, beta, ply + 1);
        }
        undo(r, c);
        if (timeUp)
            return best;
        if (isMax)
        {
            if (val > best)
            {
                best = val;
                bestR = r;
                bestC = c;
            }
            if (best > alpha)
                alpha = best;
        }
        else
        {
            if (val < best)
            {
                best = val;
                bestR = r;
                bestC = c;
            }
            if (best < beta)
                beta = best;
        }
        if (best >= winScore && isMax)
            break;
        if (best <= -winScore && !isMax)
            break;
        if (alpha >= beta)
        {
            historyScore[player][r][c]+=depth*depth;
            break;
        }
        if ((nodes & 511) == 0 && (clock() - startClock) * 1000LL / CLOCKS_PER_SEC >= limitMs)
        {
            timeUp = true;
            return best;
        }
    }
    if (!timeUp)
    {
        if (!(e.key==key&&e.depth>depth))
        {
            e.key=key;
            e.depth=depth;
            e.value=best;
            e.bestR=bestR;
            e.bestC=bestC;
            if (best <= alphaOrig)
                e.flag=TT_UPPER;
            else if (best >= betaOrig)
                e.flag=TT_LOWER;
            else
                e.flag=TT_EXACT;
        }
    }
    return best;
}
#endif
