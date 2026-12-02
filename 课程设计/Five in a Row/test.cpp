// ============================================================================
//  api3.cpp —— 井字棋（Tic-Tac-Toe），纯 Win32 API 手写版
// ----------------------------------------------------------------------------
//  双人对战：X 先手，X / O 轮流点空格落子，谁先连成一线谁赢，9 格填满则平局。
//  操作：鼠标左键点空格落子；一局结束后点任意位置（或按 R 键）重新开始。
//
//  这个程序用到的主要 Win32 知识：
//    · 窗口类注册 + 消息循环 + 窗口过程（和 api2 一样的基础骨架）
//    · WM_PAINT 里用 GDI 画图：FillRect / RoundRect / MoveToEx+LineTo / Ellipse
//    · 双缓冲绘图（内存 DC + BitBlt），彻底消除闪烁
//    · 鼠标消息：WM_LBUTTONDOWN 落子、WM_MOUSEMOVE 悬停高亮、
//                 TrackMouseEvent + WM_MOUSELEAVE 处理“鼠标移出窗口”
//    · 键盘消息：WM_KEYDOWN 按 R 重开
//    · 坐标换算：窗口像素坐标 <-> 第几行第几列
// ============================================================================

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>    // GET_X_LPARAM / GET_Y_LPARAM：从 lParam 中拆出鼠标坐标

// ----------------------------------------------------------------------------
//  常量定义
// ----------------------------------------------------------------------------

const int GRID = 3;      // 3×3 棋盘

// 每个格子里放的是什么：空格 / X / O
// 用 enum 而不是裸数字，代码里 CELL_X 比 1 好读得多
enum CellValue { CELL_EMPTY = 0, CELL_X = 1, CELL_O = 2 };

// 一局游戏的结果状态
enum GameResult
{
    RESULT_PLAYING = 0,  // 还在下
    RESULT_X_WIN   = 1,  // X 赢
    RESULT_O_WIN   = 2,  // O 赢
    RESULT_DRAW    = 3   // 平局
};

// 配色（COLORREF 是 0x00BBGGRR 格式，RGB 宏帮我们按 红/绿/蓝 顺序填写）
const COLORREF COLOR_BG    = RGB(0xF2, 0xF3, 0xF7);   // 窗口背景：浅灰蓝
const COLORREF COLOR_CELL  = RGB(0xFF, 0xFF, 0xFF);   // 空格子：白
const COLORREF COLOR_GRID  = RGB(0x37, 0x47, 0x4F);   // 网格线：深蓝灰
const COLORREF COLOR_X     = RGB(0xD3, 0x2F, 0x2F);   // X：红色
const COLORREF COLOR_O     = RGB(0x19, 0x76, 0xD2);   // O：蓝色
const COLORREF COLOR_WIN   = RGB(0xDC, 0xF3, 0xD6);   // 获胜格的浅绿底色
const COLORREF COLOR_HOVER = RGB(0xE9, 0xF1, 0xFB);   // 鼠标悬停格的浅蓝底色
const COLORREF COLOR_TEXT  = RGB(0x26, 0x32, 0x38);   // 普通文字：深灰

// 布局尺寸（单位：像素）
const int TOP_AREA = 90;    // 顶部留给状态文字的高度
const int MARGIN   = 16;    // 棋盘 / 内容与窗口边缘的留白
const int CLIENT_W = 480;   // 初始客户区宽
const int CLIENT_H = 620;   // 初始客户区高

// ----------------------------------------------------------------------------
//  全局状态
//  用一个全局结构体当然更好，这里为了教学直观，全部写成全局变量
// ----------------------------------------------------------------------------

CellValue g_board[GRID][GRID];   // 棋盘：g_board[行][列]，默认全 0（空）
int       g_turn   = CELL_X;     // 当前该谁走：CELL_X 或 CELL_O
int       g_result = RESULT_PLAYING;  // 当前局面结果

// 获胜的三连格坐标（只在有人赢时有效），初始化为 -1 表示“没有”
int g_win[3][2] = { { -1, -1 }, { -1, -1 }, { -1, -1 } };

// 鼠标当前悬停在哪一格（-1 表示没有悬停在任何可落子的格子上）
int  g_hoverR = -1;
int  g_hoverC = -1;

// 是否已经向系统登记了“鼠标离开窗口时通知我”（TrackMouseEvent 每次离开后要重新登记）
bool g_trackingLeave = false;

// 状态栏字体，在 WM_CREATE 里创建，整个程序共用一份
HFONT g_font = nullptr;

// ----------------------------------------------------------------------------
//  游戏逻辑部分
// ----------------------------------------------------------------------------

// 开始新的一局：清空棋盘、X 先手、清空结果和悬停
static void ResetGame()
{
    for (int r = 0; r < GRID; ++r)
        for (int c = 0; c < GRID; ++c)
            g_board[r][c] = CELL_EMPTY;

    g_turn   = CELL_X;                 // 永远是 X 先手
    g_result = RESULT_PLAYING;

    for (int i = 0; i < 3; ++i)
    {
        g_win[i][0] = -1;
        g_win[i][1] = -1;
    }

    g_hoverR = g_hoverC = -1;
}

// 判断棋盘是否已经被填满（用于判断平局）
static bool IsBoardFull()
{
    for (int r = 0; r < GRID; ++r)
        for (int c = 0; c < GRID; ++c)
            if (g_board[r][c] == CELL_EMPTY)
                return false;
    return true;
}

// 判断 player（CELL_X 或 CELL_O）是否已经连成一线。
// 如果赢了，顺便把赢的那三格坐标记到 g_win 里，用于绘制高亮底色。
//
// 井字棋一共 8 条可能的获胜线：
//   3 条横线、3 条竖线、2 条对角线 —— 全部穷举出来最不容易出错。
static bool CheckWin(int player)
{
    // 每条线由 3 个格子的 {行, 列} 组成
    static const int LINES[8][3][2] =
    {
        { { 0, 0 }, { 0, 1 }, { 0, 2 } },   // 第 0 行
        { { 1, 0 }, { 1, 1 }, { 1, 2 } },   // 第 1 行
        { { 2, 0 }, { 2, 1 }, { 2, 2 } },   // 第 2 行
        { { 0, 0 }, { 1, 0 }, { 2, 0 } },   // 第 0 列
        { { 0, 1 }, { 1, 1 }, { 2, 1 } },   // 第 1 列
        { { 0, 2 }, { 1, 2 }, { 2, 2 } },   // 第 2 列
        { { 0, 0 }, { 1, 1 }, { 2, 2 } },   // 主对角线：左上 -> 右下
        { { 0, 2 }, { 1, 1 }, { 2, 0 } },   // 副对角线：右上 -> 左下
    };

    for (int i = 0; i < 8; ++i)
    {
        const int (*line)[2] = LINES[i];   // 取出第 i 条线

        // 三个格子都是 player 的子 => 这条线被 player 占了
        if (g_board[line[0][0]][line[0][1]] == player &&
            g_board[line[1][0]][line[1][1]] == player &&
            g_board[line[2][0]][line[2][1]] == player)
        {
            // 记录下来，绘制时给这三格上浅绿底色
            for (int k = 0; k < 3; ++k)
            {
                g_win[k][0] = line[k][0];
                g_win[k][1] = line[k][1];
            }
            return true;
        }
    }
    return false;
}

// 某一格是不是“获胜三连”里的一格（用于给获胜格上底色）
static bool IsWinningCell(int r, int c)
{
    for (int k = 0; k < 3; ++k)
        if (g_win[k][0] == r && g_win[k][1] == c)
            return true;
    return false;
}

// ----------------------------------------------------------------------------
//  布局计算部分
// ----------------------------------------------------------------------------

// 计算棋盘（正好是正方形）在客户区中的位置。
// 做法：先算可用空间，取宽高较小者让棋盘尽量大且保持正方形，再居中。
static RECT GetBoardRect(HWND hwnd)
{
    RECT rc;
    GetClientRect(hwnd, &rc);          // 客户区 = 窗口里我们负责绘制的区域

    const int availW = (rc.right - rc.left) - MARGIN * 2;               // 可用的宽
    const int availH = (rc.bottom - rc.top) - TOP_AREA - MARGIN;        // 可用的高（扣掉顶部文字区）

    // 取较小者来决定棋盘边长；除以 3 向下取整得到格子边长（整数像素，避免模糊）
    int cell = (availW < availH ? availW : availH) / GRID;
    if (cell < 10) cell = 10;          // 防御：窗口被缩到极小时不至于除零/画崩

    const int side   = cell * GRID;    // 棋盘边长
    const int left   = (rc.right - rc.left - side) / 2;                       // 水平居中
    const int top    = TOP_AREA + (rc.bottom - rc.top - TOP_AREA - side) / 2; // 在文字区下方居中

    RECT board = { left, top, left + side, top + side };
    return board;
}

// 把“第 r 行第 c 列”换算成屏幕上该格的矩形区域
static RECT CellRect(const RECT& board, int r, int c)
{
    const int cw = (board.right  - board.left) / GRID;   // 每格宽
    const int ch = (board.bottom - board.top)  / GRID;   // 每格高（棋盘是正方形，所以 cw == ch）

    RECT cell;
    cell.left   = board.left + c * cw;
    cell.top    = board.top  + r * ch;
    cell.right  = cell.left + cw;
    cell.bottom = cell.top  + ch;
    return cell;
}

// 命中测试：给定鼠标的客户区坐标 (x, y)，算出点在第几行第几列。
// 点在棋盘外面就返回 false。
static bool HitTestCell(HWND hwnd, int x, int y, int* outR, int* outC)
{
    RECT board = GetBoardRect(hwnd);

    // 先粗判是否落在棋盘矩形内
    if (x < board.left || x >= board.right || y < board.top || y >= board.bottom)
        return false;

    const int cw = (board.right  - board.left) / GRID;
    const int ch = (board.bottom - board.top)  / GRID;

    // 相对于棋盘左上角的偏移量，除以格子尺寸就是行列号
    *outC = (x - board.left) / cw;
    *outR = (y - board.top)  / ch;

    return (*outR >= 0 && *outR < GRID && *outC >= 0 && *outC < GRID);
}

// ----------------------------------------------------------------------------
//  绘图部分
// ----------------------------------------------------------------------------

// 创建一支“圆头”画笔：
// 普通 CreatePen 画出来的线端点是方的，画 X 这种斜线会显得毛糙；
// ExtCreatePen 加 PS_ENDCAP_ROUND / PS_JOIN_ROUND 后端点变圆，视觉上柔和很多。
static HPEN MakeRoundPen(int width, COLORREF color)
{
    LOGBRUSH lb;
    lb.lbStyle = BS_SOLID;   // 实心画刷
    lb.lbColor = color;      // 颜色
    lb.lbHatch = 0;          // 不用图案

    return ExtCreatePen(
        PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
        (DWORD)width, &lb, 0, nullptr);
}

// 在一格里画 X：两条对角线
static void DrawXMark(HDC hdc, const RECT& cell, COLORREF color, int penWidth)
{
    const int pad = (cell.right - cell.left) / 4;   // 符号离格子边缘的距离

    HPEN pen = MakeRoundPen(penWidth, color);
    HGDIOBJ oldPen = SelectObject(hdc, pen);        // 换笔，并保存旧笔以便恢复

    // 左上 -> 右下
    MoveToEx(hdc, cell.left + pad, cell.top + pad, nullptr);
    LineTo(hdc, cell.right - pad, cell.bottom - pad);

    // 右上 -> 左下
    MoveToEx(hdc, cell.right - pad, cell.top + pad, nullptr);
    LineTo(hdc, cell.left + pad, cell.bottom - pad);

    SelectObject(hdc, oldPen);    // 恢复原来的笔（GDI 对象用完必须恢复/删除）
    DeleteObject(pen);
}

// 在一格里画 O：一个正圆（椭圆函数画正圆）
static void DrawOMark(HDC hdc, const RECT& cell, COLORREF color, int penWidth)
{
    const int pad = (cell.right - cell.left) / 4;

    HPEN pen = MakeRoundPen(penWidth, color);
    HGDIOBJ oldPen   = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));  // 圆圈不要填充

    Ellipse(hdc, cell.left + pad, cell.top + pad, cell.right - pad, cell.bottom - pad);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
}

// 画顶部的状态提示文字（轮到谁 / 谁赢了 / 平局）
static void DrawStatus(HDC hdc, const RECT& client)
{
    RECT area = { 0, 0, client.right, TOP_AREA };   // 顶部整条

    const wchar_t* text;
    COLORREF color;

    switch (g_result)
    {
    case RESULT_X_WIN:
        text  = L"X 获胜！点击任意位置开始新一局";
        color = COLOR_X;
        break;
    case RESULT_O_WIN:
        text  = L"O 获胜！点击任意位置开始新一局";
        color = COLOR_O;
        break;
    case RESULT_DRAW:
        text  = L"平局！点击任意位置开始新一局";
        color = COLOR_TEXT;
        break;
    default:    // RESULT_PLAYING：还没下完，提示当前轮到谁
        if (g_turn == CELL_X) { text = L"轮到 X 落子"; color = COLOR_X; }
        else                  { text = L"轮到 O 落子"; color = COLOR_O; }
        break;
    }

    SetBkMode(hdc, TRANSPARENT);    // 文字背景透明，才不会把背景色块带出来
    SetTextColor(hdc, color);

    HGDIOBJ oldFont = SelectObject(hdc, g_font);
    DrawTextW(hdc, text, -1, &area,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);  // 水平、垂直都居中，单行
    SelectObject(hdc, oldFont);
}

// 把整个画面画一遍：背景 -> 状态文字 -> 棋盘卡片 -> 16 格底色 -> X/O -> 网格线
static void DrawScene(HDC hdc, HWND hwnd, const RECT& client)
{
    // ---------- 1. 铺背景 ----------
    HBRUSH brBg = CreateSolidBrush(COLOR_BG);
    FillRect(hdc, &client, brBg);
    DeleteObject(brBg);

    // ---------- 2. 顶部状态文字 ----------
    DrawStatus(hdc, client);

    // ---------- 3. 棋盘底板：一张白色圆角“卡片” ----------
    RECT board = GetBoardRect(hwnd);

    HBRUSH brCard = CreateSolidBrush(COLOR_CELL);
    HPEN   penCard = CreatePen(PS_SOLID, 2, COLOR_GRID);

    HGDIOBJ oldBrush = SelectObject(hdc, brCard);
    HGDIOBJ oldPen   = SelectObject(hdc, penCard);

    // 向外扩 8 像素，让卡片比棋盘大一圈，形成内边距的视觉效果
    RoundRect(hdc, board.left - 8, board.top - 8,
              board.right + 8, board.bottom + 8, 16, 16);

    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(penCard);
    DeleteObject(brCard);

    // ---------- 4. 逐格画底色 + 符号 ----------
    const int cellW = (board.right - board.left) / GRID;

    for (int r = 0; r < GRID; ++r)
    {
        for (int c = 0; c < GRID; ++c)
        {
            RECT cell = CellRect(board, r, c);

            // 底色的优先级：获胜格（绿）> 悬停格（浅蓝）> 普通白格
            COLORREF tint = COLOR_CELL;

            if (IsWinningCell(r, c))
                tint = COLOR_WIN;
            else if (g_result == RESULT_PLAYING &&
                     r == g_hoverR && c == g_hoverC &&
                     g_board[r][c] == CELL_EMPTY)
                tint = COLOR_HOVER;

            HBRUSH brCell = CreateSolidBrush(tint);
            FillRect(hdc, &cell, brCell);
            DeleteObject(brCell);

            // 符号的线条粗细随格子大小缩放（窗口越大线越粗）
            int penWidth = cellW / 12;
            if (penWidth < 3) penWidth = 3;

            if (g_board[r][c] == CELL_X)
                DrawXMark(hdc, cell, COLOR_X, penWidth);
            else if (g_board[r][c] == CELL_O)
                DrawOMark(hdc, cell, COLOR_O, penWidth);
        }
    }

    // ---------- 5. 最后画网格线（压在底色上面，符号上面也压一点点，更整齐） ----------
    int lineWidth = cellW / 45;
    if (lineWidth < 2) lineWidth = 2;

    HPEN penGrid = MakeRoundPen(lineWidth, COLOR_GRID);
    HGDIOBJ oldPen2 = SelectObject(hdc, penGrid);

    for (int i = 1; i < GRID; ++i)
    {
        // 竖线：x = board.left + i * 格子宽
        int x = board.left + i * cellW;
        MoveToEx(hdc, x, board.top + 6, nullptr);
        LineTo(hdc, x, board.bottom - 6);

        // 横线：y = board.top + i * 格子高
        int y = board.top + i * cellW;
        MoveToEx(hdc, board.left + 6, y, nullptr);
        LineTo(hdc, board.right - 6, y);
    }

    SelectObject(hdc, oldPen2);
    DeleteObject(penGrid);
}

// ----------------------------------------------------------------------------
//  窗口过程：处理各种消息
// ----------------------------------------------------------------------------
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    // ------------------------------------------------------------------
    //  窗口创建：只做一次初始化，这里创建状态文字用的字体
    // ------------------------------------------------------------------
    case WM_CREATE:
        g_font = CreateFontW(
            -26,                        // 字高（负数表示“字符高度”而不是“格子高度”）
            0, 0, 0,                    // 宽、倾斜、字符角度
            FW_SEMIBOLD,                // 字重
            FALSE, FALSE, FALSE,        // 斜体、下划线、删除线
            DEFAULT_CHARSET,            // 字符集（自动匹配中文）
            OUT_TT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,          // 抗锯齿质量
            VARIABLE_PITCH | FF_SWISS,
            L"Microsoft YaHei");        // 微软雅黑
        return 0;

    // ------------------------------------------------------------------
    //  绘制消息
    //  双缓冲：先画到内存位图，再一次性“贴”到窗口上。
    //  否则每画一笔就闪一下，尤其悬停高亮时会很难看。
    // ------------------------------------------------------------------
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);      // 开始绘制，取得窗口 DC

        RECT rc;
        GetClientRect(hwnd, &rc);

        // 1) 创建“内存 DC”和一张和客户区一样大的位图
        HDC     memDC  = CreateCompatibleDC(hdc);
        HBITMAP memBmp = CreateCompatibleBitmap(hdc, rc.right - rc.left, rc.bottom - rc.top);
        HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

        // 2) 所有绘制都画在内存 DC 上（屏幕上什么都看不到）
        DrawScene(memDC, hwnd, rc);

        // 3) 把内存位图整块复制到窗口 DC —— 屏幕上一次性出现完整画面
        BitBlt(hdc, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
               memDC, 0, 0, SRCCOPY);

        // 4) 清理自己创建的 GDI 对象，避免资源泄漏
        SelectObject(memDC, oldBmp);
        DeleteObject(memBmp);
        DeleteDC(memDC);

        EndPaint(hwnd, &ps);                  // 结束绘制
        return 0;
    }

    // ------------------------------------------------------------------
    //  忽略“擦背景”消息：背景由 WM_PAINT 全权负责，返回 1 表示已处理
    //  （配合双缓冲，可以彻底避免闪烁）
    // ------------------------------------------------------------------
    case WM_ERASEBKGND:
        return 1;

    // ------------------------------------------------------------------
    //  鼠标左键按下：落子
    // ------------------------------------------------------------------
    case WM_LBUTTONDOWN:
    {
        // 一局已经结束后，点任意位置 = 重开一局，不用去找按钮
        if (g_result != RESULT_PLAYING)
        {
            ResetGame();
            InvalidateRect(hwnd, nullptr, FALSE);   // 请求重绘（FALSE：不擦背景）
            return 0;
        }

        // GET_X_LPARAM / GET_Y_LPARAM 从 lParam 里安全地拆出 16 位坐标
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);

        int r, c;

        // 只有“点在棋盘内”且“该格是空的”才落子，否则什么都不做
        if (HitTestCell(hwnd, x, y, &r, &c) && g_board[r][c] == CELL_EMPTY)
        {
            g_board[r][c] = (CellValue)g_turn;   // 把当前玩家的棋子放上去

            if (CheckWin(g_turn))
            {
                // 当前玩家连成一线 => 游戏结束
                g_result = (g_turn == CELL_X) ? RESULT_X_WIN : RESULT_O_WIN;
            }
            else if (IsBoardFull())
            {
                // 没人赢但棋盘满了 => 平局
                g_result = RESULT_DRAW;
            }
            else
            {
                // 游戏继续，换对手走
                g_turn = (g_turn == CELL_X) ? CELL_O : CELL_X;
            }

            // 悬停高亮要重新算（刚才这格已经不能落了）
            g_hoverR = g_hoverC = -1;

            InvalidateRect(hwnd, nullptr, FALSE);   // 请求重绘整个客户区
        }
        return 0;
    }

    // ------------------------------------------------------------------
    //  鼠标移动：更新“悬停格”，让空格子显示浅蓝底色
    // ------------------------------------------------------------------
    case WM_MOUSEMOVE:
    {
        // 第一次收到移动消息时，向系统登记“鼠标移出窗口请发 WM_MOUSELEAVE 给我”。
        // 注意：这个登记是一次性的，鼠标每次离开后都要重新登记，所以用 g_trackingLeave 记住状态。
        if (!g_trackingLeave)
        {
            TRACKMOUSEEVENT tme;
            tme.cbSize    = sizeof(tme);
            tme.dwFlags   = TME_LEAVE;    // 只关心“离开窗口”
            tme.hwndTrack = hwnd;
            tme.dwHoverTime = 0;
            TrackMouseEvent(&tme);
            g_trackingLeave = true;
        }

        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);

        int r, c;
        int newR = -1, newC = -1;

        // 只有“游戏进行中”+“点在空格上”才算有效悬停
        if (g_result == RESULT_PLAYING &&
            HitTestCell(hwnd, x, y, &r, &c) &&
            g_board[r][c] == CELL_EMPTY)
        {
            newR = r;
            newC = c;
        }

        // 悬停格变了才重绘，避免无谓的刷新（鼠标每动一像素都会来消息）
        if (newR != g_hoverR || newC != g_hoverC)
        {
            g_hoverR = newR;
            g_hoverC = newC;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }

    // ------------------------------------------------------------------
    //  鼠标离开窗口：清掉悬停高亮
    // ------------------------------------------------------------------
    case WM_MOUSELEAVE:
        g_trackingLeave = false;      // 登记已失效，下次进窗口时要重新登记
        g_hoverR = g_hoverC = -1;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    // ------------------------------------------------------------------
    //  键盘：按 R 键随时重新开始（大小写都认）
    // ------------------------------------------------------------------
    case WM_KEYDOWN:
        if (wParam == 'R' || wParam == 'r')
        {
            ResetGame();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    // ------------------------------------------------------------------
    //  限制窗口最小尺寸，防止被拖得太小导致棋盘画不下
    // ------------------------------------------------------------------
    case WM_GETMINMAXINFO:
    {
        MINMAXINFO* mm = (MINMAXINFO*)lParam;
        mm->ptMinTrackSize.x = 420;   // 最小宽度（含边框）
        mm->ptMinTrackSize.y = 560;   // 最小高度（含标题栏）
        return 0;
    }

    // ------------------------------------------------------------------
    //  窗口销毁：释放字体、结束消息循环
    // ------------------------------------------------------------------
    case WM_DESTROY:
        if (g_font)
        {
            DeleteObject(g_font);
            g_font = nullptr;
        }
        PostQuitMessage(0);   // 让消息循环收到 WM_QUIT 后退出
        return 0;
    }

    // 其余不关心的消息交给系统默认处理
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// ----------------------------------------------------------------------------
//  程序入口
// ----------------------------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"TicTacToeWnd";

    // 1) 注册窗口类：告诉系统“我的窗口长什么样、消息交给谁处理”
    WNDCLASS wc      = {};
    wc.lpfnWndProc   = WndProc;                 // 窗口过程
    wc.hInstance     = hInstance;               // 程序实例句柄
    wc.lpszClassName = CLASS_NAME;              // 类名，CreateWindow 时要对上
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);   // 默认箭头光标
    wc.hbrBackground = nullptr;                 // 背景我们自己画，不用系统刷

    RegisterClass(&wc);

    // 2) 计算窗口外框大小：让“客户区”正好是 CLIENT_W × CLIENT_H
    RECT wr = { 0, 0, CLIENT_W, CLIENT_H };
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);

    // 3) 创建窗口
    HWND hwnd = CreateWindowEx(
        0,
        CLASS_NAME,
        L"井字棋 —— Win32 API 版（按 R 重开）",
        WS_OVERLAPPEDWINDOW,                    // 普通可缩放窗口
        CW_USEDEFAULT, CW_USEDEFAULT,           // 由系统选个位置
        wr.right - wr.left, wr.bottom - wr.top, // 宽高（外框尺寸）
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd)
        return 0;

    // 4) 显示并首次绘制
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // 5) 消息循环：不断从队列取消息，派发给对应的窗口过程
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);   // 把键盘按键翻译成字符消息（本程序用不到，但保留是标准做法）
        DispatchMessage(&msg);    // 派发给 WndProc
    }
    return (int)msg.wParam;
}