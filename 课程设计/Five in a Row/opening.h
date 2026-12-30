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
// ---- 大师开局库：蒸馏自 gomoku.com 大师级 AI（Rapfi NNUE 引擎）前三至八手着法 ----
struct MasterLine
{
    unsigned char len;
    unsigned char rc[16];       // r0,c0, r1,c1, ...（黑先交替，规范朝向）
};
struct MasterEntry
{
    unsigned char len;
    unsigned char rc[16];       // 对称展开后的坐标序列
};
MasterEntry masterWhite[512];
MasterEntry masterBlack[512];
int masterWhiteCount = 0;
int masterBlackCount = 0;
bool masterReady = false;
bool useMasterBook = true;
// 由 distill_result.json 生成：规范朝向（黑1 (7,7)，直指白2 (6,7)、斜指白2 (6,8)）
// W 表：AI 执白时的定式序列（黑1、白2、黑3、白4、…），B 表：AI 执黑（黑1、白2、黑3、…）
MasterLine masterWhiteSrc[] = {
    {8, {7,7, 6,8, 6,9, 7,9, 8,10, 8,8, 9,8, 8,7}},
    {4, {7,7, 6,8, 5,5, 8,8}},
    {4, {7,7, 6,8, 5,6, 7,6}},
    {4, {7,7, 6,8, 5,7, 6,7}},
    {4, {7,7, 6,8, 5,8, 4,7}},
    {4, {7,7, 6,8, 5,9, 7,9}},
    {4, {7,7, 6,8, 6,5, 8,7}},
    {4, {7,7, 6,8, 6,6, 8,8}},
    {4, {7,7, 6,8, 6,7, 7,6}},
    {4, {7,7, 6,8, 6,9, 7,9}},
    {4, {7,7, 6,8, 7,5, 7,8}},
    {4, {7,7, 6,8, 7,6, 7,5}},
    {4, {7,7, 6,8, 7,8, 8,7}},
    {4, {7,7, 6,8, 7,9, 7,6}},
    {4, {7,7, 6,8, 8,5, 5,7}},
    {4, {7,7, 6,8, 8,6, 7,8}},
    {4, {7,7, 6,8, 8,7, 7,9}},
    {4, {7,7, 6,8, 8,8, 6,6}},
    {4, {7,7, 6,8, 8,9, 8,7}},
    {4, {7,7, 6,8, 9,5, 6,9}},
    {4, {7,7, 6,8, 9,6, 7,9}},
    {4, {7,7, 6,8, 9,7, 6,7}},
    {4, {7,7, 6,8, 9,8, 7,6}},
    {4, {7,7, 6,8, 9,9, 6,6}},
    {2, {7,7, 6,8}},
};
MasterLine masterBlackSrc[] = {
    {7, {7,7, 6,7, 5,6, 7,6, 5,8, 5,7, 6,9}},
    {7, {7,7, 6,8, 6,9, 7,9, 8,10, 5,8, 8,8}},
    {5, {7,7, 6,7, 5,6, 5,5, 6,8}},
    {5, {7,7, 6,7, 5,6, 5,7, 6,5}},
    {5, {7,7, 6,7, 5,6, 5,8, 7,6}},
    {5, {7,7, 6,7, 5,6, 5,9, 4,6}},
    {5, {7,7, 6,7, 5,6, 6,5, 6,8}},
    {5, {7,7, 6,7, 5,6, 6,6, 6,5}},
    {5, {7,7, 6,7, 5,6, 6,8, 6,6}},
    {5, {7,7, 6,7, 5,6, 6,9, 6,6}},
    {5, {7,7, 6,7, 5,6, 7,5, 5,8}},
    {5, {7,7, 6,7, 5,6, 7,6, 5,8}},
    {5, {7,7, 6,7, 5,6, 7,8, 5,5}},
    {5, {7,7, 6,7, 5,6, 7,9, 6,6}},
    {5, {7,7, 6,7, 5,6, 8,5, 5,8}},
    {5, {7,7, 6,7, 5,6, 8,6, 5,8}},
    {5, {7,7, 6,7, 5,6, 8,7, 6,5}},
    {5, {7,7, 6,7, 5,6, 8,8, 6,5}},
    {5, {7,7, 6,7, 5,6, 8,9, 5,5}},
    {5, {7,7, 6,7, 5,6, 9,5, 6,5}},
    {5, {7,7, 6,7, 5,6, 9,6, 5,8}},
    {5, {7,7, 6,7, 5,6, 9,7, 6,6}},
    {5, {7,7, 6,7, 5,6, 9,8, 6,5}},
    {5, {7,7, 6,7, 5,6, 9,9, 6,6}},
    {5, {7,7, 6,8, 6,9, 5,5, 5,8}},
    {5, {7,7, 6,8, 6,9, 5,6, 7,9}},
    {5, {7,7, 6,8, 6,9, 5,7, 7,9}},
    {5, {7,7, 6,8, 6,9, 5,8, 8,8}},
    {5, {7,7, 6,8, 6,9, 5,9, 8,7}},
    {5, {7,7, 6,8, 6,9, 6,5, 7,9}},
    {5, {7,7, 6,8, 6,9, 6,6, 5,8}},
    {5, {7,7, 6,8, 6,9, 6,7, 8,8}},
    {5, {7,7, 6,8, 6,9, 7,5, 5,8}},
    {5, {7,7, 6,8, 6,9, 7,6, 5,8}},
    {5, {7,7, 6,8, 6,9, 7,8, 5,8}},
    {5, {7,7, 6,8, 6,9, 8,5, 8,8}},
    {5, {7,7, 6,8, 6,9, 8,6, 7,9}},
    {5, {7,7, 6,8, 6,9, 8,7, 5,8}},
    {5, {7,7, 6,8, 6,9, 8,8, 5,8}},
    {5, {7,7, 6,8, 6,9, 8,9, 5,7}},
    {5, {7,7, 6,8, 6,9, 9,5, 7,8}},
    {5, {7,7, 6,8, 6,9, 9,6, 5,7}},
    {5, {7,7, 6,8, 6,9, 9,7, 5,7}},
    {5, {7,7, 6,8, 6,9, 9,8, 5,8}},
    {5, {7,7, 6,8, 6,9, 9,9, 5,8}},
    {3, {7,7, 6,7, 5,6}},
    {3, {7,7, 6,8, 6,9}},
};
void initMasterBook()
{
    if (masterReady) return;
    masterReady = true;
    initOpeningBook();
    for (int t = 0; t < 2; ++t)
    {
        MasterLine *src = (t == 0) ? masterWhiteSrc : masterBlackSrc;
        int n = (t == 0) ? (int)(sizeof(masterWhiteSrc) / sizeof(masterWhiteSrc[0]))
                         : (int)(sizeof(masterBlackSrc) / sizeof(masterBlackSrc[0]));
        MasterEntry *dst = (t == 0) ? masterWhite : masterBlack;
        int &cnt = (t == 0) ? masterWhiteCount : masterBlackCount;
        cnt = 0;
        for (int i = 0; i < n; ++i)
        {
            for (int k = 0; k < 8; ++k)
            {
                MasterEntry e;
                e.len = src[i].len;
                for (int j = 0; j < e.len; ++j)
                {
                    int nr, nc;
                    turnPoint(src[i].rc[2 * j], src[i].rc[2 * j + 1], k, nr, nc);
                    e.rc[2 * j] = (unsigned char)nr;
                    e.rc[2 * j + 1] = (unsigned char)nc;
                }
                bool dup = false;
                for (int j = 0; j < cnt && !dup; ++j)
                {
                    if (dst[j].len != e.len) continue;
                    bool eq = true;
                    for (int q = 0; q < 2 * e.len; ++q)
                        if (dst[j].rc[q] != e.rc[q])
                        {
                            eq = false;
                            break;
                        }
                    if (eq) dup = true;
                }
                if (!dup && cnt < 512)
                    dst[cnt++] = e;
            }
        }
    }
}
const char *openingNameOf(int r0, int c0, int r1, int c1, int r2, int c2)
{
    initOpeningBook();
    for (int i = 0; i < bookCount; ++i)
    {
        BookLine &L = bookLines[i];
        if (L.r[0] == r0 && L.c[0] == c0 && L.r[1] == r1 && L.c[1] == c1 && L.r[2] == r2 && L.c[2] == c2)
            return L.name;
    }
    return 0;
}
bool masterLookup(int player, int &r, int &c, const char *&name)
{
    if (!useOpeningBook || !useMasterBook) return false;
    initMasterBook();
    int k = alivest;
    if (k < 2 || k > 7) return false;
    int side = (k % 2 == 0) ? BLACK : WHITE;
    if (player != side) return false;
    MasterEntry *tab = (player == WHITE) ? masterWhite : masterBlack;
    int cnt = (player == WHITE) ? masterWhiteCount : masterBlackCount;
    for (int i = 0; i < cnt; ++i)
    {
        MasterEntry &e = tab[i];
        if (e.len <= k) continue;
        bool ok = true;
        for (int j = 0; j < k; ++j)
        {
            int want = (j % 2 == 0) ? BLACK : WHITE;
            if (bd[e.rc[2 * j]][e.rc[2 * j + 1]] != want)
            {
                ok = false;
                break;
            }
        }
        if (!ok) continue;
        r = e.rc[2 * k];
        c = e.rc[2 * k + 1];
        const char *nm;
        if (k == 2)
            nm = openingNameOf(e.rc[0], e.rc[1], e.rc[2], e.rc[3], r, c);
        else
            nm = openingNameOf(e.rc[0], e.rc[1], e.rc[2], e.rc[3], e.rc[4], e.rc[5]);
        name = nm ? nm : "大师定式";
        return true;
    }
    return false;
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
    if (masterLookup(player, r, c, name))
        return true;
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
