#ifndef CCPP2026_ESTIMATE_H
#define CCPP2026_ESTIMATE_H
#include <algorithm>
#include "basic.h"
#include "wuziqi.h"
using namespace std;
const int wu=100000;
const int huosi=20000;
const int chongsi=1200;
const int huosan=1000;
const int chongsan=100;
const int huoer=10;
const int chonger=1;
const int shuangsi=20000;
const int sisan=12000;
const int tongsanlu=9000;
const int shuangsan=6000;
const int gongshou=1500;
int picscore(int cnt,int huo)
{
    if (cnt>=5) return wu;
    if (huo<=0) return 0;
    if (cnt==4)
    {
        if (huo>=2) return huosi;
        return chongsi;
    }
    if (cnt==3)
    {
        if (huo>=2) return huosan;
        return chongsan;
    }
    if (cnt==2)
    {
        if (huo>=2) return huoer;
        return chonger;
    }
    return 0;
}
int getl(int r,int c,int d,int *l)
{
    int length = 0;
    while (in(r,c))
    {
        l[length++] = bd[r][c];
        r += dr[d];
        c += dc[d];
    }
    return length;
}
double lscore(const int *l,int len,int player)
{
    double tot=0;
    int i=0;
    while (i<len)
    {
        if (l[i]!=player)
        {
            ++i;
            continue;
        }
        int j=i;
        while (j<len&&l[j]==player) ++j;
        int cnt=j-i;
        int huo=0;
        if (i>0&&l[i-1]==EMPTY) ++huo;
        if (j<len&&l[j]==EMPTY) ++huo;
        tot+=picscore(cnt,huo);
        if (cnt<4&&j+1<len&&l[j]==EMPTY&&l[j+1]==player)
        {
            int k=j+1;
            while (k<len&&l[k]==player) ++k;
            int cnt2=k-j-1;
            if (cnt2<4)
            {
                int all=cnt+cnt2+1;
                if (all>=5)
                {
                    tot+=chongsi;
                }
                else
                {
                    int huo2=0;
                    if (i>0&&l[i-1]==EMPTY) ++huo2;
                    if (k<len&&l[k]==EMPTY) ++huo2;
                    tot+=picscore(cnt+cnt2,huo2);
                }
                i=k;
                continue;
            }
        }
        i=j;
    }
    return tot;
}
void lstart(int r,int c,int d, int &r0,int &c0)
{
    switch (d)
    {
    case 0:
        {
            r0=0,c0=c;
            break;
        }
    case 1:
        {
            r0=r,c0=0;
            break;
        }
    case 2:
        {
            int tp=min(r,c);
            r0=r-tp,c0=c-tp;
            break;
        }
    case 3:
        {
            int tp=min(r,bdsz-1-c);
            r0=r-tp,c0=c+tp;
            break;
        }
    }
}
void refreshl(int r,int c)
{
    int l[bdsz];
    for (int d=0;d<4;++d)
    {
        int r0,c0;
        lstart(r,c,d,r0,c0);
        int len = getl(r0,c0,d,l);
        for (int player=0;player<2;++player)
        {
            double v=lscore(l,len,player);
            score[player]+=v-lScore[d][r][c][player];
            for (int k=0; k<len; ++k)
            {
                int rr = r0 + k * dr[d];
                int cc = c0 + k * dc[d];
                lScore[d][rr][cc][player] = v;
            }
        }
    }
}
void initscore()
{
    int l[bdsz];
    score[0]=score[1]=0;
    for (int d=0;d<4;++d)
    {
        for (int i=0;i<bdsz;i++)
            for (int j=0;j<bdsz;j++)
            {
                int r0,c0;
                lstart(i,j,d,r0,c0);
                int len=getl(r0,c0,d,l);
                double vb=lscore(l,len,BLACK);
                double vw=lscore(l,len,WHITE);
                lScore[d][i][j][0]=vb;
                lScore[d][i][j][1]=vw;
                if (i==r0&&j==c0)
                {
                    score[0]+=vb;
                    score[1]+=vw;
                }
            }
    }
}
double evaluatebd()
{
    return score[0] - score[1];
}
void resetbd()
{
    zKey=0;
    score[0]=score[1]=0;
    for (int i=0;i<bdsz;i++)
    {
        for (int j=0;j<bdsz;j++)
        {
            bd[i][j]=EMPTY;
            nearnum[i][j]=0;
        }
    }
    alivest=0;
    initscore();
}
#endif
