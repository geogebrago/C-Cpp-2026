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
//yaoyizhizhaochongsichongsan: threat shape table for kill-point detection
unsigned char threatTable[19683];
bool threatTableReady = false;
int threatWinCount(int *l)
{
    int cnt = 0;
    for (int i = 0; i < 9; ++i)
    {
        if (l[i] != 0) continue;
        l[i] = 1;
        int run = 1;
        for (int k = 3; k >= 0 && l[k] == 1; --k) ++run;
        for (int k = 5; k < 9 && l[k] == 1; ++k) ++run;
        l[i] = 0;
        if (run >= 5) ++cnt;
    }
    return cnt;
}
void initThreatTable()
{
    if (threatTableReady) return;
    threatTableReady = true;
    for (int code = 0; code < 19683; ++code)
    {
        int x = code;
        int l[9];
        for (int i = 8; i >= 0; --i)
        {
            l[i] = x % 3;
            x /= 3;
        }
        unsigned char f = 0;
        if (l[4] == 1)
        {
            int run = 1;
            for (int k = 3; k >= 0 && l[k] == 1; --k) ++run;
            for (int k = 5; k < 9 && l[k] == 1; ++k) ++run;
            if (run >= 5)
                f = 1;
            else
            {
                int wp = threatWinCount(l);
                if (wp >= 2)
                    f = 2;
                else if (wp == 1)
                    f = 4;
                else
                {
                    for (int i = 0; i < 9 && !f; ++i)
                    {
                        if (l[i] != 0) continue;
                        l[i] = 1;
                        if (threatWinCount(l) >= 2)
                            f = 8;
                        l[i] = 0;
                    }
                }
            }
        }
        threatTable[code] = f;
    }
}
struct ThreatShape
{
    int five, openFour, rushFour, openThree;
};
void addThreatShape(unsigned char f, ThreatShape &t)
{
    if (f & 1) ++t.five;
    if (f & 2) ++t.openFour;
    if (f & 4) ++t.rushFour;
    if (f & 8) ++t.openThree;
}
ThreatShape threatShape(int r, int c, int player)
{
    initThreatTable();
    ThreatShape t = {0, 0, 0, 0};
    for (int d = 0; d < 4; ++d)
    {
        int code = 0;
        for (int k = -4; k <= 4; ++k)
        {
            int nr = r + k * dr[d], nc = c + k * dc[d];
            int v;
            if (k == 0)
                v = 1;
            else if (!in(nr, nc))
                v = 2;
            else if (bd[nr][nc] == EMPTY)
                v = 0;
            else if (bd[nr][nc] == player)
                v = 1;
            else
                v = 2;
            code = code * 3 + v;
        }
        addThreatShape(threatTable[code], t);
    }
    return t;
}
int bonusFromShape(const ThreatShape &t)
{
    int fours = t.openFour + t.rushFour;
    if (t.five > 0) return wu;
    if (t.openFour > 0 || fours >= 2) return shuangsi;
    if (fours >= 1 && t.openThree >= 1) return sisan;
    if (fours + t.openThree >= 3) return tongsanlu;
    if (t.openThree >= 2) return shuangsan;
    if (t.openThree == 1) return huosan;
    if (t.rushFour == 1) return chongsi;
    return 0;
}
int threatBonus(int r, int c, int player)
{
    return bonusFromShape(threatShape(r, c, player));
}
bool isKillPoint(int r, int c, int player)
{
    return threatBonus(r, c, player) >= shuangsan;
}
void threatPair(int r, int c, int player, int &atk, int &opp)
{
    initThreatTable();
    ThreatShape tp = {0, 0, 0, 0};
    ThreatShape to = {0, 0, 0, 0};
    for (int d = 0; d < 4; ++d)
    {
        int cp = 0, co = 0;
        for (int k = -4; k <= 4; ++k)
        {
            int nr = r + k * dr[d], nc = c + k * dc[d];
            int vp, vo;
            if (k == 0)
            {
                vp = 1;
                vo = 1;
            }
            else if (!in(nr, nc))
            {
                vp = 2;
                vo = 2;
            }
            else if (bd[nr][nc] == EMPTY)
            {
                vp = 0;
                vo = 0;
            }
            else if (bd[nr][nc] == player)
            {
                vp = 1;
                vo = 2;
            }
            else
            {
                vp = 2;
                vo = 1;
            }
            cp = cp * 3 + vp;
            co = co * 3 + vo;
        }
        addThreatShape(threatTable[cp], tp);
        addThreatShape(threatTable[co], to);
    }
    atk = bonusFromShape(tp);
    opp = bonusFromShape(to);
}
void ordMoves(vector<Move>& moves, int player)
{
    int opponent = player == BLACK ? WHITE : BLACK;
    for (Move& move : moves)
    {
        int atk = pointValue(move.r, move.c, player);
        int def = pointValue(move.r, move.c, opponent);
        move.score = max(static_cast<double>(atk), def*defense);
        int atkB = 0, defB = 0;
        threatPair(move.r, move.c, player, atkB, defB);
        if (atkB > 0 || defB > 0)
        {
            move.score += max(static_cast<double>(atkB), defB*defense);
            if (atkB >= huosan && defB >= huosan)
                move.score += gongshou;
        }
        move.score += historyScore[player][move.r][move.c];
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
