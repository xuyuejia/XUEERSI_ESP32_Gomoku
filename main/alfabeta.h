/**
 * ================================================================
 * alfabeta.h — Alpha-Beta 搜索引擎（Pela 移植）
 * ================================================================
 * 源文件: pela_source/alfabeta.cpp (GPLv3, (C) Petr Lastovicka)
 *
 * 声明:
 *   - alfabeta() — Alpha-Beta 递归搜索
 *   - try4()     — 强制攻防搜索（活四/冲四，无深度限制）
 *   - defend()   — 防守搜索
 *   - computer1()— 单深度迭代搜索步骤
 *   - firstMove()— 开局策略
 *   - databaseMove() — 开局库查表
 * ================================================================
 */

#ifndef ALFABETA_H
#define ALFABETA_H

#include "board.h"

#ifdef __cplusplus

/* ----------------------------------------------------------------
 * 搜索控制常量
 * ---------------------------------------------------------------- */
#define MCURMOVES   1024    /* 搜索栈容量 */
#define DEFEND_MAX  20      /* 防守搜索候选数上限 */
#define LOST_DECR   140     /* 防守评分衰减 */

/* ----------------------------------------------------------------
 * 辅助函数
 * ---------------------------------------------------------------- */

/** 棋盘距离（切比雪夫距离） */
int distance(Psquare p1, Psquare p2);

/** 检查格子是否在 winMoves 中 */
bool notInWinMove(Psquare p);

/** 将格子加入 winMoves 缓冲区 */
void addWinMove(Psquare p);

/* ----------------------------------------------------------------
 * 核心搜索函数
 * ---------------------------------------------------------------- */

/**
 * Alpha-Beta 递归搜索
 * @param _careful 是否精细搜索（双玩家攻击）
 * @param strike   0=防守, 1=攻击
 * @param player1  当前玩家 (0=AI, 1=对手)
 * @param logWin   是否记录 win 组合
 * @param last     上一手棋
 * @return >0=胜, 0=平/未知, <0=负
 */
int alfabeta(bool _careful, int strike, int player1,
             int logWin, Psquare last);

/**
 * 强制攻防搜索（活四/冲四局面）
 * 无深度限制，专门处理迫近胜负的局面
 * @return 最佳防守格（攻击方）/ 必胜格（防守方）
 */
Psquare try4(int player1);

/**
 * 防守搜索——在 winMoves 候选列表中找最佳防守
 * @return 评分
 */
int defend(void);

/**
 * 单深度迭代搜索步骤
 * 每步包含: 攻击搜索 → 测试搜索 → 防守搜索
 */
void computer1(void);

/**
 * 开局策略——处理前几手棋
 * 包含: 天元开局、第2手响应、开局库查表
 */
void firstMove(void);

/**
 * 开局库查表——从 data[] 中匹配当前局面
 * 支持 8 种对称变换
 */
void databaseMove(void);

/**
 * 禁手检查（五子棋规则不需要，始终返回 false）
 */
bool checkForbid(Psquare p, int player);

#endif /* __cplusplus */

#endif /* ALFABETA_H */
