/**
 * ================================================================
 * evaluate.h — 五子棋评估引擎（Pela 移植）
 * ================================================================
 * 源文件: pela_source/piskcomp.cpp gen()/evaluate()/getEval()/findMax()
 *
 * 声明:
 *   - K[262144] 模式查找表（1MB PSRAM）
 *   - evaluate_init() — 生成模式表
 *   - evaluate() — 增量评估
 *   - getEval() / findMax() / getBestEval() — 评分与选点
 * ================================================================
 */

#ifndef EVALUATE_H
#define EVALUATE_H

#include "board.h"

#ifdef __cplusplus

/**
 * 模式表指针 — evaluate_init() 中动态分配（1MB PSRAM）
 * 不能作为全局数组（会导致 DRAM 溢出）
 */
extern PR2 *K;

/* ----------------------------------------------------------------
 * C++ 内部函数
 * ---------------------------------------------------------------- */

/** 生成模式表 K[262144] */
void gen(void);

/** 增量评估：更新 p0 及其周围 4 格范围的评分 */
void evaluate(Psquare p0);

/** 获取玩家对某格的综合评分 */
int getEval(int player, Psquare p);

/** 获取某格综合评分（两玩家取优） */
int getEval(Psquare p);

/** 全局最高评价格搜索 */
Psquare findMax(void);

/** 启发式最优落子（含随机性） */
void getBestEval(void);

/** 前瞻评估（AHEAD_DEPTH 层） */
int lookAhead(int player1);

/** 评估 winMoves 缓冲区 */
void evalWinMoves(void);

/** 随机数生成器（移植 Windows API → 标准 C） */
unsigned rnd(unsigned maxValue);

#endif /* __cplusplus */

/* ----------------------------------------------------------------
 * C 可调用接口
 * ---------------------------------------------------------------- */
#ifdef __cplusplus
extern "C" {
#endif

/** 初始化评估引擎：生成 K 表 */
void evaluate_init(void);

#ifdef __cplusplus
}
#endif

#endif /* EVALUATE_H */
