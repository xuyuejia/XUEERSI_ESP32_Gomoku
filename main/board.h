/**
 * ================================================================
 * board.h — 五子棋棋盘数据结构（Pela 引擎移植）
 * ================================================================
 * 源文件: pela_source/board.h (GPLv3, (C) Petr Lastovicka)
 *
 * 本文件定义:
 *   - Tsquare 链表图棋盘网格（17×17 含边界哨兵）
 *   - Tprior  增量评估缓存（4 方向评分 + 双向链表）
 *   - 8 方向指针导航宏（nxtS/nxtP/prvP 等）
 *   - 棋型评估常量（H10~H4）
 *   - C/C++ 互操作接口（extern "C"）
 *
 * 外部可通过 extern "C" 接口调用:
 *   board_init()     — 初始化棋盘
 *   board_reset()    — 重置棋盘（新游戏）
 *   board_export()   — 导出 15×15 二维数组
 *   board_test_ping()— 互操作验证（返回 42）
 * ================================================================
 */

#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

/* ----------------------------------------------------------------
 * 棋型评估常量（非常重要，来自原版 Pela 引擎）
 * 五子棋规则（info_exact5=0, info_caro=0, info_renju=0）
 * ---------------------------------------------------------------- */
const int
    H10=2,   H11=6,    H12=10,
    H20=23,  H21=158,  H22=175,
    H30=256, H31=511,  H4=2047;

/* ----------------------------------------------------------------
 * Pela 核心数据结构（仅 C++ 编译）
 * ---------------------------------------------------------------- */
#ifdef __cplusplus

/** 棋盘符号类型 */
typedef int Tsymbol;

/* 前向声明 */
struct Tsquare;
/** 指向棋盘格子的指针类型 */
typedef Tsquare *Psquare;

/**
 * Tprior — 一个玩家在单个格子上的评估缓存
 * pv     : 4 方向合计评分
 * ps[4]  : 4 个方向各自评分
 * i      : 所在高分链表编号（0=不在链表, 1/2/3=goodMoves 链表）
 * nxt/pre: 双向链表指针
 */
struct Tprior
{
    int     pv;
    int     ps[4];
    int     i;
    Psquare nxt;
    Psquare *pre;
};

/**
 * Tsquare — 棋盘上的一个格子
 * z          : 0=空, 1=玩家(黑), 2=AI(白), 3=边界哨兵
 * h[0]/h[1]  : 玩家/AI 的评估缓存
 * x, y       : 棋盘坐标（0..14）
 * inWinMoves : 指向 winMoves1 数组的指针（防守搜索用）
 */
struct Tsquare
{
    Tsymbol   z;
    Tprior    h[2];
    short     x, y;
    Psquare  *inWinMoves;
};

/**
 * PR2 — 模式表中单个条目（K[262144] 的表项）
 * h[0]/h[1] : 玩家/AI 对该 9 格排列的评估分
 */
struct PR2
{
    short h[2];
};

/* ----------------------------------------------------------------
 * 全局变量（extern 声明，定义在 board.cpp / evaluate.cpp 中）
 * ---------------------------------------------------------------- */
/** 8 方向指针偏移量（字节，基于 sizeof(Tsquare) * grid_step） */
extern int diroff[9];

/** 已落子数、封锁格数 */
extern int moves, blockCount;

/** 棋盘尺寸 */
extern int width, height, height2;

/** 搜索深度 */
extern int depth;

/** AI 搜索终止标志: 0=继续, 2=超时, 3=找到必胜 */
extern int terminateAI;

/** 搜索节点计数器 */
extern int benchmark;

/** 当前递归深度 */
extern int dpth;

/** 双方总评估分 */
extern int sum[2];

/** winMoves1 缓冲区的评估分 */
extern int winEval[512];

/** win 组合的深度 */
extern int winMoveDepth[2];

/** 搜索状态标志 */
extern bool attackDone, defendDone, defendDone1, testDone;
extern bool depthReached, carefulAttack, carefulDefend;

/** 棋盘指针: board=分配起始, boardb=棋盘起始, boardk=棋盘结束 */
extern Psquare board, boardb, boardk;

/** AI 搜索用: 最优结果、威胁、最高评价格 */
extern Psquare resultMove, loss4, highestEval;

/** 上一手棋 */
extern Psquare lastMove;

/** 最佳落子、备用落子 */
extern Psquare bestMove, holdMove;

/** 高分格链表：goodMoves[评分等级][玩家] */
extern Psquare goodMoves[4][2];

/** winMoves 缓冲区指针 */
#define MWINMOVES 512
extern Psquare winMoves1[MWINMOVES], *UwinMoves;

/** win 组合的起始格 */
extern Psquare winMove[2];

/** 搜索栈（alfabeta 递归用） */
#define MCURMOVES 1024
extern Psquare curMoves[MCURMOVES];

/* ----------------------------------------------------------------
 * 8 方向导航宏（基于字节偏移的链表图导航）
 *
 * 方向编码（注释来自原版 init()）:
 *   5(NW)  4(N)   3(NE)
 *   6(W)   8(·)   2(E)
 *   7(SW)  0(S)   1(SE)
 *
 * ⚠️ 重要：nxtQ/nxtP/prvQ/prvP 宏依赖调用域中的局部变量 s
 *   s 应为 int 类型，持有当前方向的字节步长（通常来自 diroff[i]）。
 *   典型用法: int s = diroff[i]; nxtP(p, 1);
 * ---------------------------------------------------------------- */
/** 沿方向步进 n 格，返回新指针（不修改原指针） */
#define nxtQ(p,i)  ((Psquare)(((char*)(p))+(i)*s))
/** 逆方向步进 n 格，返回新指针 */
#define prvQ(p,i)  ((Psquare)(((char*)(p))-(i)*s))
/** 沿方向步进并修改指针 */
#define nxtP(p,i)  (p=(Psquare)(((char*)(p))+(i)*s))
/** 逆方向步进并修改指针 */
#define prvP(p,i)  (p=(Psquare)(((char*)(p))-(i)*s))
/** 获取 diroff[s] 方向的邻居（s 是方向索引 0..7） */
#define nxtS(p,s)  ((Psquare)(((char*)(p))+diroff[s]))
/** 获取 diroff[s] 偏移 i 方向的邻居 */
#define nxtI(p,s,i) ((Psquare)(((char*)(p))+diroff[((s)+(i))&7]))

/* ----------------------------------------------------------------
 * 辅助模板函数
 *
 * ⚠️ Pela 原版命名反直觉:
 *    amin → 实际取最大值 (x = max(x, m)): if (x < m) x = m
 *    amax → 实际取最小值 (x = min(x, m)): if (x > m) x = m
 * ---------------------------------------------------------------- */
/** Pela: 取较大值（命名误导，实为 max） */
template <class T> inline void amin(T &x, int m) { if (x < m) x = m; }
/** Pela: 取较小值（命名误导，实为 min） */
template <class T> inline void amax(T &x, int m) { if (x > m) x = m; }
/** 限幅: clamp(x, l, h) */
template <class T> inline void aminmax(T &x, int l, int h)
{
    if (x < l) x = l;
    if (x > h) x = h;
}

/* ----------------------------------------------------------------
 * 核心函数声明（C++ 内部使用）
 * ---------------------------------------------------------------- */

/** 棋盘初始化（原版 init()） */
void init(void);

/** 坐标 → 格子指针 */
Psquare Square(int x, int y);

/** 增量评估：更新格子和周边格子的评分 */
void evaluate(Psquare p0);

/** 获取某玩家对某格的评分 */
int getEval(int player, Psquare p);
int getEval(Psquare p);

/** 全局最高评价格搜索 */
void getBestEval(void);

/** 启发式最优落子 → 返回最高评价格指针 */
Psquare findMax(void);

/** Alpha-Beta 递归搜索 */
int alfabeta(bool _careful, int strike, int player1,
             int logWin, Psquare last = 0);

/** 强制攻防搜索（活四/冲四，无深度限制） */
Psquare try4(int player1);

/** 防守搜索 */
int defend(void);

/** 单深度迭代搜索步骤 */
void computer1(void);

/** 开局策略 */
void firstMove(void);

/** 开局库查表 */
void databaseMove(void);

/** 落子（仅检查合法性，不实际放置） */
bool doMove(Psquare p);

/** 禁手检查 */
bool checkForbid(Psquare p, int player);

/** winMoves 管理 */
void evalWinMoves(void);
void addWinMove(Psquare p);
bool notInWinMove(Psquare p);

#endif /* __cplusplus */

/* ----------------------------------------------------------------
 * C 可调用接口（extern "C"）
 * ---------------------------------------------------------------- */
#ifdef __cplusplus
extern "C" {
#endif

/** C/C++ 混合编译验证：返回 42 表示互操作正常 */
int board_test_ping(void);

/** 初始化棋盘（分配内存、设边界哨兵、计算方向偏移） */
void board_init(void);

/** 重置棋盘状态（保留已分配内存，清零所有格子） */
void board_reset(void);

/** 将 Pela 链表图棋盘导出为 15×15 二维数组
 *  out[15][15]: 0=空, 1=玩家, 2=AI */
void board_export(uint8_t out[15][15]);

/** PSRAM 验证：分配 1MB 并读写测试
 *  返回 0=成功, -1=失败 */
int board_psram_check(void);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_H */
