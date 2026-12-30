#ifndef CCPP2026_OPENING_H
#define CCPP2026_OPENING_H
#include "basic.h"
#include "wuziqi.h"
using namespace std;
// 开局定式库：26 种连珠标准开局（黑1天元，直指白2(6,7)、斜指白2(6,8)）
struct OpeningDef
{
    const char *name;
    int kind;       // 0 直指（白2在(6,7)） 1 斜指（白2在(6,8)）
    int r3, c3;     // 黑3坐标
    int prio;       // 同型定式的首选优先级
};
OpeningDef openingDefs[26] = {
    {"寒星",0,5,7,0},{"溪月",0,5,8,0},{"疏星",0,5,9,0},
    {"花月",0,6,8,2},{"残月",0,6,9,0},{"雨月",0,7,8,1},
    {"金星",0,7,9,0},{"松月",0,8,7,0},{"丘月",0,8,8,0},
    {"新月",0,8,9,0},{"瑞星",0,9,7,0},{"山月",0,9,8,0},
    {"游星",0,9,9,0},
    {"长星",1,5,9,0},{"峡月",1,6,9,0},{"恒星",1,7,9,0},
    {"水月",1,8,9,0},{"流星",1,9,9,0},{"云月",1,7,8,1},
    {"浦月",1,8,8,2},{"岚月",1,9,8,0},{"银月",1,8,7,0},
    {"明星",1,9,7,0},{"斜月",1,8,6,0},{"名月",1,9,6,0},
    {"彗星",1,9,5,0},
};
struct BookLine
{
    const char *name;
    int r[3], c[3];
    int prio;
};
BookLine bookLines[208];
int bookCount = 0;
bool bookReady = false;
bool useOpeningBook = true;
void turnPoint(int r, int c, int k, int &nr, int &nc)
{
    int dr = r - bdsz / 2, dc = c - bdsz / 2;
    for (int t = 0; t < (k & 3); ++t)
    {
        int ndr = dc, ndc = -dr;
        dr = ndr;
        dc = ndc;
    }
    if (k & 4)
        dc = -dc;
    nr = dr + bdsz / 2;
    nc = dc + bdsz / 2;
}
void initOpeningBook()
{
    if (bookReady) return;
    bookReady = true;
    bookCount = 0;
    for (int i = 0; i < 26; ++i)
    {
        OpeningDef &d = openingDefs[i];
        int w2r = 6, w2c = d.kind == 0 ? 7 : 8;
        for (int k = 0; k < 8; ++k)
        {
            BookLine L;
            L.name = d.name;
            L.prio = d.prio;
            turnPoint(7, 7, k, L.r[0], L.c[0]);
            turnPoint(w2r, w2c, k, L.r[1], L.c[1]);
            turnPoint(d.r3, d.c3, k, L.r[2], L.c[2]);
            bool dup = false;
            for (int j = 0; j < bookCount && !dup; ++j)
                if (bookLines[j].r[1] == L.r[1] && bookLines[j].c[1] == L.c[1] &&
                    bookLines[j].r[2] == L.r[2] && bookLines[j].c[2] == L.c[2])
                    dup = true;
            if (dup) continue;
            bookLines[bookCount++] = L;
        }
    }
}
bool openingLookup(int player, int &r, int &c, const char *&name)
{
    name = 0;
    if (!useOpeningBook) return false;
    initOpeningBook();
    int k = alivest;
    if (k == 0)
    {
        if (player != BLACK) return false;
        r = bdsz / 2;
        c = bdsz / 2;
        name = "天元";
        return true;
    }
    if (k == 1)
    {
        if (player != WHITE || bd[bdsz / 2][bdsz / 2] != BLACK) return false;
        r = 6;
        c = 8;                  // 白2斜指应手（浦月定式的白2）
        name = "斜指";
        return true;
    }
    if (k > 3) return false;
    int bestPrio = -1, br = -1, bc = -1;
    const char *bestName = 0;
    for (int i = 0; i < bookCount; ++i)
    {
        BookLine &L = bookLines[i];
        bool ok = true;
        for (int j = 0; j < k; ++j)
        {
            int want = (j % 2 == 0) ? BLACK : WHITE;
            if (bd[L.r[j]][L.c[j]] != want)
            {
                ok = false;
                break;
            }
        }
        if (!ok) continue;
        if (k == 3)
        {
            if (L.prio > bestPrio)
            {
                bestPrio = L.prio;
                bestName = L.name;
            }
            continue;
        }
        int side = (k % 2 == 0) ? BLACK : WHITE;
        if (player != side) continue;
        if (L.prio > bestPrio)
        {
            bestPrio = L.prio;
            bestName = L.name;
            br = L.r[k];
            bc = L.c[k];
        }
    }
    if (k == 3)
    {
        name = bestName;
        return false;
    }
    if (br < 0) return false;
    r = br;
    c = bc;
    name = bestName;
    return true;
}
#endif
