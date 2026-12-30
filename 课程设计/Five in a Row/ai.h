#ifndef CCPP2026_AI_H
#define CCPP2026_AI_H
//yaoyizhizhaochongsichongsamdejiedian
#include<bits/stdc++.h>
#include"opening.h"
using namespace std;
struct AIResult
{
    int r, c;
    int depth;
    long long nodes;
    double score;
    double seconds;
    const char *opening;
};
AIResult aiMove(int aiColor)
{
    AIResult res;
    res.r = res.c = -1;
    res.depth = 0;
    res.nodes = 0;
    res.score = 0.0;
    res.seconds = 0.0;
    res.opening = 0;
    startClock = clock();
    nodes = 0;
    timeUp = false;
    int bookR = -1, bookC = -1;
    const char *opName = 0;
    bool bookHit = openingLookup(aiColor, bookR, bookC, opName);
    res.opening = opName;
    if (bookHit && bookR >= 0 && bookC >= 0)
    {
        res.r = bookR;
        res.c = bookC;
        res.nodes = nodes;
        res.seconds = (clock() - startClock) / (double)CLOCKS_PER_SEC;
        return res;
    }
    clear_tt();
    vector<Move> moves = generateMoves();
    if (moves.empty())
        return res;
    if (moves.size() == 1)
    {
        res.r = moves[0].r;
        res.c = moves[0].c;
        res.seconds = (clock() - startClock) / (double)CLOCKS_PER_SEC;
        return res;
    }
    for (size_t i=0;i<moves.size();++i)
        if (fiveAt(moves[i].r,moves[i].c,aiColor))
        {
            res.r=moves[i].r;
            res.c=moves[i].c;
            res.depth=1;
            res.seconds=(clock()-startClock)/(double)CLOCKS_PER_SEC;
            return res;
        }
    vector<pair<int,int> > oppWins;
    for (size_t i=0;i<moves.size();++i)
        if (fiveAt(moves[i].r,moves[i].c,1-aiColor))
            oppWins.push_back(make_pair(moves[i].r,moves[i].c));
    if ((int)oppWins.size()==1)
    {
        moves.clear();
        moves.push_back({oppWins[0].first,oppWins[0].second,0});
    }
    ordMoves(moves, aiColor);
    if (moves.size() > maxMoves)
        moves.resize(maxMoves);
    int killR=-1,killC=-1;
    int saveLimit=limitMs;
    limitMs=min(limitMs,1200);
    bool killFound=vcf(aiColor,12,killR,killC);
    if (!killFound&&score[aiColor]>=chongsan)
    {
        limitMs=min(saveLimit,3000);
        killFound=vct(aiColor,10,killR,killC);
    }
    limitMs=saveLimit;
    if (killFound)
    {
        res.r=killR;
        res.c=killC;
        res.depth=maxDepth;
        res.nodes=nodes;
        res.seconds=(clock()-startClock)/(double)CLOCKS_PER_SEC;
        return res;
    }
    int oppR=-1,oppC=-1;
    bool oppFound=false;
    if (score[1-aiColor]>=chongsan)
    {
        limitMs=min(saveLimit,4000);
        oppFound=vcf(1-aiColor,12,oppR,oppC);
        if (!oppFound)
            oppFound=vct(1-aiColor,10,oppR,oppC);
        limitMs=saveLimit;
    }
    if (oppFound&&oppR>=0&&oppC>=0)
    {
        //yaoyizhizhaochongsichongsan: 反做杀候选优先，攻守兼备优先于单纯堵点
        vector<Move> ordered;
        bool blockAdded=false;
        for (size_t i=0;i<moves.size();++i)
            if (moves[i].r==oppR&&moves[i].c==oppC&&threatBonus(oppR,oppC,aiColor)>=chongsi)
            {
                ordered.push_back(moves[i]);
                moves.erase(moves.begin()+i);
                blockAdded=true;
                break;
            }
        for (size_t i=0;i<moves.size();)
        {
            if (threatBonus(moves[i].r,moves[i].c,aiColor)>=chongsi)
            {
                ordered.push_back(moves[i]);
                moves.erase(moves.begin()+i);
            }
            else
                ++i;
        }
        if (!blockAdded)
        {
            bool found=false;
            for (size_t i=0;i<moves.size();++i)
                if (moves[i].r==oppR&&moves[i].c==oppC)
                {
                    ordered.push_back(moves[i]);
                    moves.erase(moves.begin()+i);
                    found=true;
                    break;
                }
            if (!found)
                ordered.push_back({oppR,oppC,0});
        }
        for (size_t i=0;i<moves.size();++i)
            ordered.push_back(moves[i]);
        moves.swap(ordered);
        if ((int)moves.size()>maxMoves)
            moves.resize(maxMoves);
    }
    const bool aiIsBlack = (aiColor == BLACK);
    int bestR = moves[0].r, bestC = moves[0].c;
    double bestKey = 0.0;
    auto rootKey = [&](int r, int c, int depth, double alpha, double beta) -> double
    {
        domove(r, c, aiColor);
        double key;
        if (win(r, c))
        {
            key = winScore + depth;
        }
        else
        {
            double a2 = aiIsBlack ? alpha : -beta;
            double b2 = aiIsBlack ? beta : -alpha;
            double v = minmax(1 - aiColor, depth - 1, a2, b2, 1);
            key = aiIsBlack ? v : -v;
        }
        undo(r, c);
        return key;
    };
    for (int depth = 1; depth <= maxDepth; ++depth)
    {
        for (size_t i = 0; i < moves.size(); ++i)
            if (moves[i].r == bestR && moves[i].c == bestC)
            {
                swap(moves[0], moves[i]);
                break;
            }
        double localBest = -infScore;
        int localR = bestR, localC = bestC;
        bool haveFirst = false;
        bool aborted = false;
        for (size_t i = 0; i < moves.size(); ++i)
        {
            if (depth > 1 && (clock() - startClock) * 1000LL / CLOCKS_PER_SEC >= limitMs)
            {
                timeUp = true;
                aborted = true;
                break;
            }
            const int r = moves[i].r, c = moves[i].c;
            double key;
            if (!haveFirst)
            {
                key = rootKey(r, c, depth, -infScore, infScore);
                if (timeUp)
                {
                    aborted = true;
                    break;
                }
                haveFirst = true;
                localBest = key;
                localR = r;
                localC = c;
                continue;
            }
            if (depth == 1)
            {
                key = rootKey(r, c, depth, -infScore, infScore);
            }
            else
            {
                key = rootKey(r, c, depth, localBest, localBest + 1e-6);
                if (!timeUp && key > localBest)
                    key = rootKey(r, c, depth, localBest, infScore);
            }
            if (timeUp)
            {
                aborted = true;
                break;
            }
            if (key > localBest)
            {
                localBest = key;
                localR = r;
                localC = c;
            }
        }
        if (!aborted && haveFirst)
        {
            bestR = localR;
            bestC = localC;
            bestKey = localBest;
            res.depth = depth;
        }
        if (bestKey >= winScore)
            break;
        if (bestKey <= -winScore)
            break;
        if (aborted || (clock() - startClock) * 1000LL / CLOCKS_PER_SEC >= limitMs)
            break;
    }
    res.r = bestR;
    res.c = bestC;
    res.nodes = nodes;
    res.score = bestKey;
    res.seconds = (clock() - startClock) / (double)CLOCKS_PER_SEC;
    return res;
}
#endif
