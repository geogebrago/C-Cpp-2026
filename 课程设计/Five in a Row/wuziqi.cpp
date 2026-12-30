#define UNICODE
#define _UNICODE
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include<iostream>
#include<Windows.h>
#include<windowsx.h>
#include<random>
#include "wuziqi.h"
#include "basic.h"
#include "estimate.h"
#include "win.h"
#include "move.h"
#include "way.h"
#include "vcf.h"
#include "minmax.h"
#include "ai.h"
using namespace std;
HMODULE g_gdi=0;
#define GDI_PTR(n) decltype(&n) p##n=0;
GDI_PTR(CreateSolidBrush)
GDI_PTR(CreatePen)
GDI_PTR(SelectObject)
GDI_PTR(DeleteObject)
GDI_PTR(GetStockObject)
GDI_PTR(RoundRect)
GDI_PTR(Ellipse)
GDI_PTR(MoveToEx)
GDI_PTR(LineTo)
GDI_PTR(CreateCompatibleDC)
GDI_PTR(CreateCompatibleBitmap)
GDI_PTR(BitBlt)
GDI_PTR(DeleteDC)
GDI_PTR(CreateFontW)
GDI_PTR(GetDeviceCaps)
GDI_PTR(SetBkMode)
GDI_PTR(SetTextColor)
#undef GDI_PTR
void load_gdi()
{
    g_gdi=LoadLibraryW(L"gdi32.dll");
#define GDI_LOAD(n) p##n=reinterpret_cast<decltype(&n)>(reinterpret_cast<void*>(GetProcAddress(g_gdi,#n)));
    GDI_LOAD(CreateSolidBrush)
    GDI_LOAD(CreatePen)
    GDI_LOAD(SelectObject)
    GDI_LOAD(DeleteObject)
    GDI_LOAD(GetStockObject)
    GDI_LOAD(RoundRect)
    GDI_LOAD(Ellipse)
    GDI_LOAD(MoveToEx)
    GDI_LOAD(LineTo)
    GDI_LOAD(CreateCompatibleDC)
    GDI_LOAD(CreateCompatibleBitmap)
    GDI_LOAD(BitBlt)
    GDI_LOAD(DeleteDC)
    GDI_LOAD(CreateFontW)
    GDI_LOAD(GetDeviceCaps)
    GDI_LOAD(SetBkMode)
    GDI_LOAD(SetTextColor)
#undef GDI_LOAD
}
#define CreateSolidBrush pCreateSolidBrush
#define CreatePen pCreatePen
#define SelectObject pSelectObject
#define DeleteObject pDeleteObject
#define GetStockObject pGetStockObject
#define RoundRect pRoundRect
#define Ellipse pEllipse
#define MoveToEx pMoveToEx
#define LineTo pLineTo
#define CreateCompatibleDC pCreateCompatibleDC
#define CreateCompatibleBitmap pCreateCompatibleBitmap
#define BitBlt pBitBlt
#define DeleteDC pDeleteDC
#define CreateFontW pCreateFontW
#define GetDeviceCaps pGetDeviceCaps
#define SetBkMode pSetBkMode
#define SetTextColor pSetTextColor
int bd[bdsz][bdsz],nearnum[bdsz][bdsz];
double score[2];
int dr[4]={1,0,1,1},dc[4]={0,1,1,-1};
mt19937 gen(time(0));
double lScore[4][bdsz][bdsz][2];
int alivest;
unsigned long long zKey;
unsigned long long zobrist[2][bdsz][bdsz];
unsigned long long sideKey[2];
TTEntry tt[TT_SIZE];
int historyScore[2][bdsz][bdsz];
const int winW=760,winH=880;
const int topH=112,botH=78;
const int pad=24;
const COLORREF cBg=RGB(0x1B,0x1D,0x22);
const COLORREF cWood=RGB(0xE4,0xBC,0x80);
const COLORREF cWoodEdge=RGB(0x8A,0x62,0x36);
const COLORREF cLine=RGB(0x6B,0x4A,0x2A);
const COLORREF cText=RGB(0xEC,0xEC,0xEC);
const COLORREF cDim=RGB(0x9A,0xA0,0xA6);
const COLORREF cAccent=RGB(0xFF,0xB4,0x54);
const COLORREF cWin=RGB(0x59,0xD8,0x7A);
const COLORREF cLose=RGB(0xFF,0x6B,0x6B);
const COLORREF cBtn=RGB(0x2E,0x33,0x3B);
const COLORREF cBtnHover=RGB(0x3D,0x45,0x50);
const COLORREF cBtnEdge=RGB(0x55,0x5E,0x6B);
const UINT WM_AI_DONE=WM_APP+1;
HWND g_hwnd=0;
HANDLE g_thread=0;
int g_disp[bdsz][bdsz];
int g_winMask[bdsz][bdsz];
int g_turn=BLACK;
int g_human=BLACK,g_ai=WHITE;
int g_state=0;
int g_choosing=1;
int g_lastR=-1,g_lastC=-1;
int g_hoverR=-1,g_hoverC=-1;
int g_hintR[3],g_hintC[3],g_hintN=0;
int g_aiThinking=0;
int g_aiRetry=0;
int g_btnHover=-1;
int g_tracking=0;
AIResult g_aires;
vector< pair<int,int> > g_history;
HFONT g_fontBig=0,g_fontMid=0,g_fontSm=0;
HCURSOR g_hand=0,g_arrow=0;
int g_dpi=96;
double g_humanRate=50.0,g_aiRate=50.0;
int S(int v)
{
    return MulDiv(v,g_dpi,96);
}
RECT board_rect(HWND hwnd)
{
    RECT rc;
    GetClientRect(hwnd,&rc);
    int aw=rc.right-2*S(pad);
    int ah=rc.bottom-S(topH)-S(botH)-2*S(pad);
    int side=min(aw,ah);
    if (side<bdsz) side=bdsz;
    int cell=side/bdsz;
    int bs=cell*bdsz;
    int left=(rc.right-bs)/2;
    int top=S(topH)+(rc.bottom-S(topH)-S(botH)-bs)/2;
    RECT b={left,top,left+bs,top+bs};
    return b;
}
void grid_xy(const RECT &b,int cell,int r,int c,int &x,int &y)
{
    x=b.left+cell/2+c*cell;
    y=b.top+cell/2+r*cell;
}
bool hit_cell(HWND hwnd,int px,int py,int &r,int &c)
{
    RECT b=board_rect(hwnd);
    if (px<b.left||px>=b.right||py<b.top||py>=b.bottom) return 0;
    int cell=(b.right-b.left)/bdsz;
    c=(px-b.left)/cell;
    r=(py-b.top)/cell;
    return r>=0&&r<bdsz&&c>=0&&c<bdsz;
}
RECT btn_rect(HWND hwnd,int i)
{
    RECT rc;
    GetClientRect(hwnd,&rc);
    const int w=S(132),h=S(46),gap=S(22);
    int total=3*w+2*gap;
    int x=(rc.right-total)/2;
    int y=rc.bottom-S(botH)+(S(botH)-h)/2;
    RECT r={x+i*(w+gap),y,x+i*(w+gap)+w,y+h};
    return r;
}
int hit_btn(HWND hwnd,int px,int py)
{
    for (int i=0;i<3;i++)
    {
        RECT r=btn_rect(hwnd,i);
        if (px>=r.left&&px<r.right&&py>=r.top&&py<r.bottom) return i;
    }
    return -1;
}
RECT choice_rect(HWND hwnd,int i)
{
    RECT rc;
    GetClientRect(hwnd,&rc);
    const int w=S(160),h=S(46),gap=S(28);
    int total=2*w+gap;
    int x=(rc.right-total)/2;
    int y=rc.bottom-S(botH)+(S(botH)-h)/2;
    RECT r={x+i*(w+gap),y,x+i*(w+gap)+w,y+h};
    return r;
}
int hit_choice(HWND hwnd,int px,int py)
{
    for (int i=0;i<2;i++)
    {
        RECT r=choice_rect(hwnd,i);
        if (px>=r.left&&px<r.right&&py>=r.top&&py<r.bottom) return i;
    }
    return -1;
}
void update_rate()
{
    if (g_choosing)
    {
        g_humanRate=50.0;
        g_aiRate=50.0;
        return;
    }
    if (g_state==1)
    {
        g_humanRate=100.0;
        g_aiRate=0.0;
        return;
    }
    if (g_state==2)
    {
        g_humanRate=0.0;
        g_aiRate=100.0;
        return;
    }
    if (g_state==3)
    {
        g_humanRate=50.0;
        g_aiRate=50.0;
        return;
    }
    int winPts[2]={0,0};
    for (int r=0;r<bdsz;r++)
        for (int c=0;c<bdsz;c++)
        {
            if (bd[r][c]!=EMPTY||nearnum[r][c]==0) continue;
            if (fiveAt(r,c,BLACK)) winPts[BLACK]++;
            if (fiveAt(r,c,WHITE)) winPts[WHITE]++;
        }
    if (winPts[g_turn]>0)
    {
        g_humanRate=(g_turn==g_human)?99.0:1.0;
        g_aiRate=100.0-g_humanRate;
        return;
    }
    int opp=1-g_turn;
    if (winPts[opp]>=2)
    {
        g_humanRate=(opp==g_human)?99.0:1.0;
        g_aiRate=100.0-g_humanRate;
        return;
    }
    double d=score[g_human]-score[g_ai];
    if (g_turn==g_human)
        d+=150.0;
    else
        d-=150.0;
    g_humanRate=100.0/(1.0+exp(-d/3000.0));
    if (g_humanRate<2.0) g_humanRate=2.0;
    if (g_humanRate>98.0) g_humanRate=98.0;
    g_aiRate=100.0-g_humanRate;
}
void snapshot()
{
    for (int i=0;i<bdsz;i++)
        for (int j=0;j<bdsz;j++)
            g_disp[i][j]=bd[i][j];
    update_rate();
}
void mark_win(int r,int c)
{
    memset(g_winMask,0,sizeof(g_winMask));
    int p=bd[r][c];
    for (int d=0;d<4;d++)
    {
        int rr[bdsz],cc[bdsz],n=0,cnt=1;
        rr[n]=r;
        cc[n]=c;
        n++;
        for (int k=1;k<=4;k++)
        {
            int nr=r+k*dr[d],nc=c+k*dc[d];
            if (!in(nr,nc)||bd[nr][nc]!=p) break;
            rr[n]=nr;
            cc[n]=nc;
            n++;
            cnt++;
        }
        for (int k=1;k<=4;k++)
        {
            int nr=r-k*dr[d],nc=c-k*dc[d];
            if (!in(nr,nc)||bd[nr][nc]!=p) break;
            rr[n]=nr;
            cc[n]=nc;
            n++;
            cnt++;
        }
        if (cnt>=5)
        {
            for (int i=0;i<n;i++)
                g_winMask[rr[i]][cc[i]]=1;
            return;
        }
    }
}
void fill_round(HDC hdc,RECT r,int rad,COLORREF fill,COLORREF edge)
{
    HBRUSH b=CreateSolidBrush(fill);
    HPEN p=CreatePen(PS_SOLID,max(1,S(2)),edge);
    HGDIOBJ ob=SelectObject(hdc,b);
    HGDIOBJ op=SelectObject(hdc,p);
    RoundRect(hdc,r.left,r.top,r.right,r.bottom,rad,rad);
    SelectObject(hdc,op);
    SelectObject(hdc,ob);
    DeleteObject(b);
    DeleteObject(p);
}
void ring(HDC hdc,int x,int y,int rad,COLORREF col,int w)
{
    HPEN p=CreatePen(PS_SOLID,w,col);
    HGDIOBJ op=SelectObject(hdc,p);
    HGDIOBJ ob=SelectObject(hdc,GetStockObject(NULL_BRUSH));
    Ellipse(hdc,x-rad,y-rad,x+rad,y+rad);
    SelectObject(hdc,ob);
    SelectObject(hdc,op);
    DeleteObject(p);
}
void draw_stone(HDC hdc,int x,int y,int rad,int player)
{
    COLORREF fill,edge,gloss;
    if (player==BLACK)
    {
        fill=RGB(0x20,0x20,0x20);
        edge=RGB(0x05,0x05,0x05);
        gloss=RGB(0x66,0x66,0x66);
    }
    else
    {
        fill=RGB(0xF2,0xF2,0xEE);
        edge=RGB(0xA8,0xA8,0xA0);
        gloss=RGB(0xFF,0xFF,0xFF);
    }
    HBRUSH br=CreateSolidBrush(fill);
    HPEN pn=CreatePen(PS_SOLID,max(1,S(2)),edge);
    HGDIOBJ ob=SelectObject(hdc,br);
    HGDIOBJ op=SelectObject(hdc,pn);
    Ellipse(hdc,x-rad,y-rad,x+rad,y+rad);
    HBRUSH gb=CreateSolidBrush(gloss);
    HGDIOBJ ob2=SelectObject(hdc,gb);
    HGDIOBJ op2=SelectObject(hdc,GetStockObject(NULL_PEN));
    int gr=rad/4;
    Ellipse(hdc,x-rad/3-gr,y-rad/3-gr,x-rad/3+gr,y-rad/3+gr);
    SelectObject(hdc,op2);
    SelectObject(hdc,ob2);
    SelectObject(hdc,op);
    SelectObject(hdc,ob);
    DeleteObject(gb);
    DeleteObject(br);
    DeleteObject(pn);
}
void draw_board(HDC hdc,HWND hwnd)
{
    RECT b=board_rect(hwnd);
    int bs=b.right-b.left;
    int cell=bs/bdsz;
    int rad=cell*42/100;
    RECT card={b.left-S(10),b.top-S(10),b.right+S(10),b.bottom+S(10)};
    fill_round(hdc,card,S(14),cWood,cWoodEdge);
    HPEN gp=CreatePen(PS_SOLID,max(1,S(2)),cLine);
    HGDIOBJ op=SelectObject(hdc,gp);
    int x0=b.left+cell/2,y0=b.top+cell/2;
    int x1=x0+(bdsz-1)*cell,y1=y0+(bdsz-1)*cell;
    for (int i=0;i<bdsz;i++)
    {
        int x=x0+i*cell,y=y0+i*cell;
        MoveToEx(hdc,x,y0,NULL);
        LineTo(hdc,x,y1);
        MoveToEx(hdc,x0,y,NULL);
        LineTo(hdc,x1,y);
    }
    SelectObject(hdc,op);
    DeleteObject(gp);
    const int star[5][2]={{3,3},{3,11},{11,3},{11,11},{7,7}};
    HBRUSH sb=CreateSolidBrush(cLine);
    HGDIOBJ ob=SelectObject(hdc,sb);
    HGDIOBJ op2=SelectObject(hdc,GetStockObject(NULL_PEN));
    for (int i=0;i<5;i++)
    {
        int x,y;
        grid_xy(b,cell,star[i][0],star[i][1],x,y);
        Ellipse(hdc,x-S(4),y-S(4),x+S(4),y+S(4));
    }
    SelectObject(hdc,op2);
    SelectObject(hdc,ob);
    DeleteObject(sb);
    for (int i=0;i<bdsz;i++)
        for (int j=0;j<bdsz;j++)
            if (g_disp[i][j]!=EMPTY)
            {
                int x,y;
                grid_xy(b,cell,i,j,x,y);
                draw_stone(hdc,x,y,rad,g_disp[i][j]);
            }
    for (int i=0;i<g_hintN;i++)
    {
        int x,y;
        grid_xy(b,cell,g_hintR[i],g_hintC[i],x,y);
        ring(hdc,x,y,rad+S(3),cWin,max(1,S(2)));
        wchar_t num[8];
        swprintf(num,8,L"%d",i+1);
        SetBkMode(hdc,TRANSPARENT);
        SetTextColor(hdc,cWin);
        RECT tr={x-rad,y-rad,x+rad,y+rad};
        HGDIOBJ of=SelectObject(hdc,g_fontMid);
        DrawTextW(hdc,num,-1,&tr,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        SelectObject(hdc,of);
    }
    if (g_state==0&&!g_aiThinking&&g_turn==g_human&&g_hoverR>=0&&g_hoverC>=0&&g_disp[g_hoverR][g_hoverC]==EMPTY)
    {
        int x,y;
        grid_xy(b,cell,g_hoverR,g_hoverC,x,y);
        ring(hdc,x,y,rad,RGB(0x40,0x2C,0x14),max(1,S(2)));
    }
    if (g_state==1||g_state==2)
    {
        for (int i=0;i<bdsz;i++)
            for (int j=0;j<bdsz;j++)
                if (g_winMask[i][j])
                {
                    int x,y;
                    grid_xy(b,cell,i,j,x,y);
                    ring(hdc,x,y,rad+S(3),cAccent,max(1,S(3)));
                }
    }
    if (g_lastR>=0&&g_lastC>=0)
    {
        int x,y;
        grid_xy(b,cell,g_lastR,g_lastC,x,y);
        HBRUSH lb=CreateSolidBrush(RGB(0xE0,0x32,0x32));
        HGDIOBJ ob2=SelectObject(hdc,lb);
        HGDIOBJ op3=SelectObject(hdc,GetStockObject(NULL_PEN));
        Ellipse(hdc,x-S(4),y-S(4),x+S(4),y+S(4));
        SelectObject(hdc,op3);
        SelectObject(hdc,ob2);
        DeleteObject(lb);
    }
}
const wchar_t *wopening(const char *s)
{
    static wchar_t buf[32];
    if (s==0)
    {
        buf[0]=0;
        return buf;
    }
    MultiByteToWideChar(CP_UTF8,0,s,-1,buf,32);
    return buf;
}
void draw_status(HDC hdc,HWND hwnd)
{
    RECT rc;
    GetClientRect(hwnd,&rc);
    SetBkMode(hdc,TRANSPARENT);
    const wchar_t *text;
    COLORREF col=cText;
    if (g_choosing)
    {
        text=L"请选择先后手";
        col=cAccent;
    }
    else if (g_state==1)
    {
        text=L"你赢了！按 R 开始新局";
        col=cWin;
    }
    else if (g_state==2)
    {
        text=L"AI 赢了！按 R 开始新局";
        col=cLose;
    }
    else if (g_state==3)
    {
        text=L"平局！按 R 开始新局";
        col=cDim;
    }
    else if (g_aiThinking)
    {
        text=L"AI 思考中…";
        col=cAccent;
    }
    else if (g_aiRetry)
    {
        text=L"AI 线程创建失败 · 按 T 重试";
        col=cLose;
    }
    else if (g_turn==g_human)
        text=g_human==BLACK?L"你的回合 · 黑棋":L"你的回合 · 白棋";
    else
        text=g_ai==BLACK?L"AI 回合 · 黑棋":L"AI 回合 · 白棋";
    RECT r1={0,S(4),rc.right,S(44)};
    SetTextColor(hdc,col);
    HGDIOBJ of=SelectObject(hdc,g_fontBig);
    DrawTextW(hdc,text,-1,&r1,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    int bw=min(S(440),(int)rc.right-S(140));
    if (bw<S(160)) bw=S(160);
    int bx=(rc.right-bw)/2;
    wchar_t hbuf[32],abuf[32];
    swprintf(hbuf,32,L"你 %.1f%%",g_humanRate);
    swprintf(abuf,32,L"AI %.1f%%",g_aiRate);
    SelectObject(hdc,g_fontSm);
    SetTextColor(hdc,cWin);
    RECT rh={bx,S(46),bx+bw,S(64)};
    DrawTextW(hdc,hbuf,-1,&rh,DT_LEFT|DT_BOTTOM|DT_SINGLELINE);
    SetTextColor(hdc,cLose);
    RECT ra={bx,S(46),bx+bw,S(64)};
    DrawTextW(hdc,abuf,-1,&ra,DT_RIGHT|DT_BOTTOM|DT_SINGLELINE);
    RECT bar={bx,S(66),bx+bw,S(78)};
    HBRUSH bb=CreateSolidBrush(cBtn);
    FillRect(hdc,&bar,bb);
    DeleteObject(bb);
    int hw=(int)(bw*g_humanRate/100.0+0.5);
    if (hw<0) hw=0;
    if (hw>bw) hw=bw;
    RECT hb={bx,S(66),bx+hw,S(78)};
    HBRUSH hbr=CreateSolidBrush(cWin);
    FillRect(hdc,&hb,hbr);
    DeleteObject(hbr);
    RECT ab={bx+hw,S(66),bx+bw,S(78)};
    HBRUSH abr=CreateSolidBrush(cLose);
    FillRect(hdc,&ab,abr);
    DeleteObject(abr);
    wchar_t info[160];
    info[0]=0;
    if (g_aires.depth>0||g_aires.nodes>0||g_aires.seconds>0||g_aires.opening!=0)
    {
        int n=0;
        if (g_aires.opening!=0)
            n+=swprintf(info+n,160-n,L"开局 %ls   ",wopening(g_aires.opening));
        swprintf(info+n,160-n,L"深度 %d   节点 %lld   用时 %.2f 秒",g_aires.depth,g_aires.nodes,g_aires.seconds);
    }
    RECT r2={0,S(84),rc.right,S(104)};
    SetTextColor(hdc,cDim);
    DrawTextW(hdc,info,-1,&r2,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    SelectObject(hdc,of);
}
void draw_buttons(HDC hdc,HWND hwnd)
{
    SetBkMode(hdc,TRANSPARENT);
    if (g_choosing)
    {
        const wchar_t *text[2]={L"执黑先手",L"执白后手"};
        for (int i=0;i<2;i++)
        {
            RECT r=choice_rect(hwnd,i);
            fill_round(hdc,r,S(12),i==g_btnHover?cBtnHover:cBtn,cBtnEdge);
            SetTextColor(hdc,cText);
            HGDIOBJ of=SelectObject(hdc,g_fontMid);
            DrawTextW(hdc,text[i],-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            SelectObject(hdc,of);
        }
        return;
    }
    const wchar_t *text[3]={L"悔棋 U",L"提示 H",L"新局 R"};
    for (int i=0;i<3;i++)
    {
        RECT r=btn_rect(hwnd,i);
        fill_round(hdc,r,S(12),i==g_btnHover?cBtnHover:cBtn,cBtnEdge);
        SetTextColor(hdc,cText);
        HGDIOBJ of=SelectObject(hdc,g_fontMid);
        DrawTextW(hdc,text[i],-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        SelectObject(hdc,of);
    }
}
void draw_scene(HDC hdc,HWND hwnd)
{
    RECT rc;
    GetClientRect(hwnd,&rc);
    HBRUSH b=CreateSolidBrush(cBg);
    FillRect(hdc,&rc,b);
    DeleteObject(b);
    draw_status(hdc,hwnd);
    draw_board(hdc,hwnd);
    draw_buttons(hdc,hwnd);
}
void init_zobrist()
{
    for (int player=0;player<2;++player)
    {
        for (int r=0;r<bdsz;++r)
        {
            for (int c=0;c<bdsz;++c)
            {
                zobrist[player][r][c]=((unsigned long long)gen()<<32)|gen();
            }
        }
    }
    sideKey[0]=((unsigned long long)gen()<<32)|gen();
    sideKey[1]=((unsigned long long)gen()<<32)|gen();
    zKey=0;
}
void clear_tt()
{
    memset(tt,0,sizeof(tt));
    memset(historyScore,0,sizeof(historyScore));
}
void launch_ai(HWND hwnd);
void reset_game(HWND hwnd)
{
    if (g_aiThinking) return;
    resetbd();
    g_history.clear();
    g_state=0;
    g_choosing=1;
    g_turn=BLACK;
    g_lastR=g_lastC=-1;
    g_hoverR=g_hoverC=-1;
    g_hintN=0;
    g_aiRetry=0;
    g_aires=AIResult();
    memset(g_winMask,0,sizeof(g_winMask));
    snapshot();
    InvalidateRect(hwnd,NULL,FALSE);
}
void do_undo(HWND hwnd)
{
    if (g_aiThinking||g_choosing) return;
    int steps=0;
    int removed[2]={0,0};
    while (!g_history.empty()&&(removed[BLACK]==0||removed[WHITE]==0))
    {
        int r=g_history.back().first,c=g_history.back().second;
        g_history.pop_back();
        ++removed[bd[r][c]];
        undo(r,c);
        steps++;
    }
    if (steps==0) return;
    g_state=0;
    g_turn=(alivest%2==0)?BLACK:WHITE;
    g_lastR=g_lastC=-1;
    g_hoverR=g_hoverC=-1;
    g_hintN=0;
    g_aiRetry=0;
    g_aires=AIResult();
    memset(g_winMask,0,sizeof(g_winMask));
    snapshot();
    if (g_turn==g_ai)
        launch_ai(hwnd);
    else
        InvalidateRect(hwnd,NULL,FALSE);
}
void do_hint(HWND hwnd)
{
    if (g_aiThinking||g_choosing||g_state!=0||g_turn!=g_human) return;
    vector<Move> tips=generateMoves();
    ordMoves(tips,g_human);
    g_hintN=min((int)tips.size(),3);
    for (int i=0;i<g_hintN;i++)
    {
        g_hintR[i]=tips[i].r;
        g_hintC[i]=tips[i].c;
    }
    InvalidateRect(hwnd,NULL,FALSE);
}
DWORD WINAPI ai_thread(LPVOID)
{
    g_aires=aiMove(g_ai);
    if (g_hwnd) PostMessage(g_hwnd,WM_AI_DONE,0,0);
    return 0;
}
void launch_ai(HWND hwnd)
{
    g_aiThinking=1;
    g_aiRetry=0;
    if (g_thread)
    {
        CloseHandle(g_thread);
        g_thread=0;
    }
    int retryCount=0;
    while (g_thread==0&&retryCount<5)
    {
        g_thread=CreateThread(NULL,0,ai_thread,NULL,0,NULL);
        if (g_thread==0) retryCount++;
    }
    if (g_thread==0)
    {
        g_aiThinking=0;
        g_aiRetry=1;
        MessageBoxW(hwnd,L"无法创建 AI 线程！按 T 重试。",L"错误",MB_ICONERROR);
    }
    InvalidateRect(hwnd,NULL,FALSE);
}
void retry_ai(HWND hwnd)
{
    if (g_choosing||!g_aiRetry||g_aiThinking||g_state!=0) return;
    launch_ai(hwnd);
}
void choose_side(HWND hwnd,int color)
{
    if (!g_choosing||g_aiThinking) return;
    g_human=color;
    g_ai=1-color;
    g_choosing=0;
    g_turn=BLACK;
    g_hoverR=g_hoverC=-1;
    g_btnHover=-1;
    snapshot();
    if (g_turn==g_ai)
        launch_ai(hwnd);
    else
        InvalidateRect(hwnd,NULL,FALSE);
}
void play_move(HWND hwnd,int r,int c)
{
    if (g_aiThinking||g_choosing||g_state!=0||g_turn!=g_human) return;
    if (!in(r,c)||bd[r][c]!=EMPTY) return;
    domove(r,c,g_human);
    g_history.push_back({r,c});
    g_lastR=r;
    g_lastC=c;
    g_hintN=0;
    if (win(r,c))
    {
        g_state=1;
        mark_win(r,c);
        snapshot();
        InvalidateRect(hwnd,NULL,FALSE);
        return;
    }
    if (alivest>=bdsz*bdsz)
    {
        g_state=3;
        snapshot();
        InvalidateRect(hwnd,NULL,FALSE);
        return;
    }
    snapshot();
    g_turn=g_ai;
    launch_ai(hwnd);
}
void human_click(HWND hwnd,int px,int py)
{
    int r,c;
    if (!hit_cell(hwnd,px,py,r,c)) return;
    play_move(hwnd,r,c);
}
LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wParam,LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
        g_hwnd=hwnd;
        g_fontBig=CreateFontW(-S(28),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,VARIABLE_PITCH|FF_SWISS,L"Microsoft YaHei");
        g_fontMid=CreateFontW(-S(20),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,VARIABLE_PITCH|FF_SWISS,L"Microsoft YaHei");
        g_fontSm=CreateFontW(-S(16),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,VARIABLE_PITCH|FF_SWISS,L"Microsoft YaHei");
        g_hand=LoadCursor(NULL,IDC_HAND);
        g_arrow=LoadCursor(NULL,IDC_ARROW);
        init_zobrist();
        resetbd();
        g_choosing=1;
        g_turn=BLACK;
        snapshot();
        return 0;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc=BeginPaint(hwnd,&ps);
        RECT rc;
        GetClientRect(hwnd,&rc);
        HDC mem=CreateCompatibleDC(hdc);
        HBITMAP bmp=CreateCompatibleBitmap(hdc,rc.right,rc.bottom);
        HGDIOBJ ob=SelectObject(mem,bmp);
        draw_scene(mem,hwnd);
        BitBlt(hdc,0,0,rc.right,rc.bottom,mem,0,0,SRCCOPY);
        SelectObject(mem,ob);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd,&ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEMOVE:
    {
        if (!g_tracking)
        {
            TRACKMOUSEEVENT tme;
            tme.cbSize=sizeof(tme);
            tme.dwFlags=TME_LEAVE;
            tme.hwndTrack=hwnd;
            tme.dwHoverTime=0;
            TrackMouseEvent(&tme);
            g_tracking=1;
        }
        int px=GET_X_LPARAM(lParam),py=GET_Y_LPARAM(lParam);
        int nr=-1,nc=-1,r,c;
        if (g_state==0&&!g_choosing&&!g_aiThinking&&g_turn==g_human&&hit_cell(hwnd,px,py,r,c)&&g_disp[r][c]==EMPTY)
        {
            nr=r;
            nc=c;
        }
        int nb=g_choosing?hit_choice(hwnd,px,py):hit_btn(hwnd,px,py);
        if (nr!=g_hoverR||nc!=g_hoverC||nb!=g_btnHover)
        {
            g_hoverR=nr;
            g_hoverC=nc;
            g_btnHover=nb;
            InvalidateRect(hwnd,NULL,FALSE);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        g_tracking=0;
        g_hoverR=g_hoverC=-1;
        g_btnHover=-1;
        InvalidateRect(hwnd,NULL,FALSE);
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lParam)==HTCLIENT)
        {
            POINT p;
            GetCursorPos(&p);
            ScreenToClient(hwnd,&p);
            SetCursor((g_choosing?hit_choice(hwnd,p.x,p.y):hit_btn(hwnd,p.x,p.y))>=0?g_hand:g_arrow);
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN:
    {
        int px=GET_X_LPARAM(lParam),py=GET_Y_LPARAM(lParam);
        if (g_choosing)
        {
            int b=hit_choice(hwnd,px,py);
            if (b==0) choose_side(hwnd,BLACK);
            else if (b==1) choose_side(hwnd,WHITE);
            return 0;
        }
        int b=hit_btn(hwnd,px,py);
        if (b==0) do_undo(hwnd);
        else if (b==1) do_hint(hwnd);
        else if (b==2) reset_game(hwnd);
        else human_click(hwnd,px,py);
        return 0;
    }
    case WM_KEYDOWN:
        if (wParam=='U'||wParam=='u') do_undo(hwnd);
        else if (wParam=='H'||wParam=='h') do_hint(hwnd);
        else if (wParam=='R'||wParam=='r') reset_game(hwnd);
        else if (wParam=='T'||wParam=='t') retry_ai(hwnd);
        else if (wParam>='1'&&wParam<='3'&&(int)(wParam-'1')<g_hintN)
            play_move(hwnd,g_hintR[wParam-'1'],g_hintC[wParam-'1']);
        return 0;
    case WM_AI_DONE:
        if (g_thread)
        {
            WaitForSingleObject(g_thread,INFINITE);
            CloseHandle(g_thread);
            g_thread=0;
        }
        g_aiThinking=0;
        if (g_aires.r==-1||g_aires.c==-1)
            g_state=3;
        else
        {
            int r=g_aires.r,c=g_aires.c;
            domove(r,c,g_ai);
            g_history.push_back({r,c});
            g_lastR=r;
            g_lastC=c;
            g_hintN=0;
            if (win(r,c))
            {
                g_state=2;
                mark_win(r,c);
            }
            else if (alivest>=bdsz*bdsz)
                g_state=3;
            else
                g_turn=g_human;
        }
        snapshot();
        InvalidateRect(hwnd,NULL,FALSE);
        return 0;
    case WM_GETMINMAXINFO:
    {
        MINMAXINFO *mm=(MINMAXINFO*)lParam;
        mm->ptMinTrackSize.x=S(560);
        mm->ptMinTrackSize.y=S(640);
        return 0;
    }
    case WM_DESTROY:
        if (g_thread)
        {
            timeUp=true;
            WaitForSingleObject(g_thread,5000);
            CloseHandle(g_thread);
            g_thread=0;
        }
        g_hwnd=0;
        if (g_fontBig) DeleteObject(g_fontBig);
        if (g_fontMid) DeleteObject(g_fontMid);
        if (g_fontSm) DeleteObject(g_fontSm);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd,msg,wParam,lParam);
}
int WINAPI WinMain(HINSTANCE hInst,HINSTANCE,LPSTR,int nShow)
{
    load_gdi();
    ShowWindow(GetConsoleWindow(),SW_HIDE);
    SetProcessDPIAware();
    HDC dc=GetDC(NULL);
    g_dpi=GetDeviceCaps(dc,LOGPIXELSY);
    ReleaseDC(NULL,dc);
    RECT wa={0,0,0,0};
    SystemParametersInfo(SPI_GETWORKAREA,0,&wa,0);
    const wchar_t CLASS_NAME[]=L"FiveInARowWnd";
    WNDCLASS wc={};
    wc.lpfnWndProc=WndProc;
    wc.hInstance=hInst;
    wc.lpszClassName=CLASS_NAME;
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hbrBackground=NULL;
    RegisterClass(&wc);
    RECT wr={0,0,min(S(winW),(int)(wa.right-wa.left)-S(40)),min(S(winH),(int)(wa.bottom-wa.top)-S(60))};
    AdjustWindowRect(&wr,WS_OVERLAPPEDWINDOW,FALSE);
    int ww=wr.right-wr.left,wh=wr.bottom-wr.top;
    int wx=wa.left+(wa.right-wa.left-ww)/2;
    int wy=wa.top+(wa.bottom-wa.top-wh)/2;
    if (wx<wa.left) wx=wa.left;
    if (wy<wa.top) wy=wa.top;
    HWND hwnd=CreateWindowEx(0,CLASS_NAME,L"五子棋 · Win32",WS_OVERLAPPEDWINDOW,
        wx,wy,ww,wh,NULL,NULL,hInst,NULL);
    if (!hwnd) return 0;
    ShowWindow(hwnd,nShow);
    UpdateWindow(hwnd);
    MSG msg;
    while (GetMessage(&msg,NULL,0,0)>0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}