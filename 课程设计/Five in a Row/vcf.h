#ifndef CCPP2026_VCF_H
#define CCPP2026_VCF_H
#include <vector>
#include <utility>
#include "estimate.h"
#include "move.h"
#include "win.h"
#include "way.h"
#include "wuziqi.h"
using namespace std;
bool kill_timeout()
{
    return (clock()-startClock)*1000LL/CLOCKS_PER_SEC>=limitMs;
}
void putStone(int r,int c,int player)
{
    bd[r][c]=player;
    for (int i=max(0,r-2);i<=min(bdsz-1,r+2);++i)
        for (int j=max(0,c-2);j<=min(bdsz-1,c+2);++j)
            ++nearnum[i][j];
}
void takeStone(int r,int c)
{
    bd[r][c]=EMPTY;
    for (int i=max(0,r-2);i<=min(bdsz-1,r+2);++i)
        for (int j=max(0,c-2);j<=min(bdsz-1,c+2);++j)
            --nearnum[i][j];
}
bool fiveAt(int r,int c,int player)
{
    if (!in(r,c)||bd[r][c]!=EMPTY) return false;
    for (int d=0;d<4;++d)
    {
        int cnt=1;
        for (int k=1;k<=4;++k)
        {
            int nr=r+k*dr[d],nc=c+k*dc[d];
            if (!in(nr,nc)||bd[nr][nc]!=player) break;
            cnt++;
        }
        for (int k=1;k<=4;++k)
        {
            int nr=r-k*dr[d],nc=c-k*dc[d];
            if (!in(nr,nc)||bd[nr][nc]!=player) break;
            cnt++;
        }
        if (cnt>=5) return true;
    }
    return false;
}
int lineCells(int r,int c,int d,int *l,int *rr,int *cc)
{
    int n=0;
    for (int k=-4;k<=4;++k)
    {
        int nr=r+k*dr[d],nc=c+k*dc[d];
        if (!in(nr,nc)) continue;
        l[n]=bd[nr][nc];
        rr[n]=nr;
        cc[n]=nc;
        n++;
    }
    return n;
}
int lineWinPoints(int *l,int len,int *rr,int *cc,int player,vector<pair<int,int> > &pts)
{
    int cnt=0;
    for (int i=0;i<len;++i)
    {
        if (l[i]!=EMPTY) continue;
        l[i]=player;
        int c=1;
        for (int k=i-1;k>=0&&l[k]==player;--k) c++;
        for (int k=i+1;k<len&&l[k]==player;++k) c++;
        l[i]=EMPTY;
        if (c>=5)
        {
            pts.push_back(make_pair(rr[i],cc[i]));
            cnt++;
        }
    }
    return cnt;
}
int getWinPoints(int r,int c,int player,vector<pair<int,int> > &pts)
{
    pts.clear();
    for (int d=0;d<4;++d)
    {
        int l[9],rr[9],cc[9];
        int len=lineCells(r,c,d,l,rr,cc);
        lineWinPoints(l,len,rr,cc,player,pts);
    }
    return (int)pts.size();
}
int collectLiveFourPoints(int r,int c,int player,vector<pair<int,int> > &lfp)
{
    lfp.clear();
    for (int d=0;d<4;++d)
    {
        int l[9],rr[9],cc[9];
        int len=lineCells(r,c,d,l,rr,cc);
        int stones=0;
        for (int i=0;i<len;++i)
            if (l[i]==player) stones++;
        if (stones<3) continue;
        for (int i=0;i<len;++i)
        {
            if (l[i]!=EMPTY) continue;
            l[i]=player;
            vector<pair<int,int> > tmp;
            int m=lineWinPoints(l,len,rr,cc,player,tmp);
            l[i]=EMPTY;
            if (m>=2)
                lfp.push_back(make_pair(rr[i],cc[i]));
        }
    }
    return (int)lfp.size();
}
bool hasFourMove(int player)
{
    vector<Move> moves=generateMoves();
    for (size_t i=0;i<moves.size();++i)
    {
        int r=moves[i].r,c=moves[i].c;
        putStone(r,c,player);
        vector<pair<int,int> > wp;
        int n=getWinPoints(r,c,player,wp);
        takeStone(r,c);
        if (n>=1) return true;
    }
    return false;
}
bool kill_search(int player,int depth,int allowThree,int &mr,int &mc)
{
    if (kill_timeout()) return false;
    nodes++;
    vector<Move> moves=generateMoves();
    if (moves.empty()) return false;
    int opp=1-player;
    for (size_t i=0;i<moves.size();++i)
        if (fiveAt(moves[i].r,moves[i].c,player))
        {
            mr=moves[i].r;
            mc=moves[i].c;
            return true;
        }
    if (depth<=0) return false;
    vector<pair<int,int> > oppWins;
    for (size_t i=0;i<moves.size();++i)
        if (fiveAt(moves[i].r,moves[i].c,opp))
            oppWins.push_back(make_pair(moves[i].r,moves[i].c));
    if ((int)oppWins.size()>=2) return false;
    int forceR=-1,forceC=-1;
    if ((int)oppWins.size()==1)
    {
        forceR=oppWins[0].first;
        forceC=oppWins[0].second;
    }
    ordMoves(moves,player);
    for (size_t i=0;i<moves.size();++i)
    {
        if (kill_timeout()) return false;
        int r=moves[i].r,c=moves[i].c;
        if (forceR>=0&&(r!=forceR||c!=forceC)) continue;
        putStone(r,c,player);
        vector<pair<int,int> > wp;
        int n=getWinPoints(r,c,player,wp);
        bool ok=false;
        if (n>=2)
        {
            ok=true;
        }
        else if (n==1)
        {
            int br=wp[0].first,bc=wp[0].second;
            if (!fiveAt(br,bc,opp))
            {
                putStone(br,bc,opp);
                int nr=-1,nc=-1;
                if (kill_search(player,depth-1,allowThree,nr,nc))
                    ok=true;
                takeStone(br,bc);
            }
        }
        else if (allowThree)
        {
            vector<pair<int,int> > lfp;
            int ln=collectLiveFourPoints(r,c,player,lfp);
            if (ln>=1&&!hasFourMove(opp))
            {
                if (ln>=2)
                {
                    ok=true;
                }
                else
                {
                    int pr=lfp[0].first,pc=lfp[0].second;
                    vector<pair<int,int> > defs;
                    defs.push_back(make_pair(pr,pc));
                    for (int d=0;d<4;++d)
                    {
                        int l[9],rr[9],cc[9];
                        int len=lineCells(r,c,d,l,rr,cc);
                        int idx=-1;
                        for (int t=0;t<len;++t)
                            if (rr[t]==pr&&cc[t]==pc) idx=t;
                        if (idx<0) continue;
                        l[idx]=player;
                        vector<pair<int,int> > wps;
                        lineWinPoints(l,len,rr,cc,player,wps);
                        l[idx]=EMPTY;
                        for (size_t t=0;t<wps.size();++t)
                        {
                            bool dup=false;
                            for (size_t u=0;u<defs.size();++u)
                                if (defs[u].first==wps[t].first&&defs[u].second==wps[t].second)
                                    dup=true;
                            if (!dup)
                                defs.push_back(wps[t]);
                        }
                        break;
                    }
                    ok=true;
                    for (size_t t=0;t<defs.size()&&ok;++t)
                    {
                        int dr2=defs[t].first,dc2=defs[t].second;
                        if (bd[dr2][dc2]!=EMPTY) continue;
                        if (fiveAt(dr2,dc2,opp))
                        {
                            ok=false;
                            break;
                        }
                        putStone(dr2,dc2,opp);
                        int nr=-1,nc=-1;
                        if (!kill_search(player,depth-1,allowThree,nr,nc))
                            ok=false;
                        takeStone(dr2,dc2);
                    }
                }
            }
        }
        takeStone(r,c);
        if (ok)
        {
            mr=r;
            mc=c;
            return true;
        }
    }
    return false;
}
bool vcf(int player,int depth,int &mr,int &mc)
{
    return kill_search(player,depth,0,mr,mc);
}
bool vct(int player,int depth,int &mr,int &mc)
{
    return kill_search(player,depth,1,mr,mc);
}
#endif
