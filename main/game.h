/**
 * ================================================================
 * game.h — 五子棋游戏逻辑层（中文注释版）
 * ================================================================
 *
 * 【依赖】board.h（棋盘数据）、ai_bridge.h（AI 接口）
 * 【创建日期】2026-06-25  |  【最后修改】2026-06-27
 *
 * 管理职责：
 *   - 游戏状态机：标题→设置→玩家回合→AI思考→胜/负/平
 *   - 难度等级：EASY/MEDIUM/HARD（影响 AI 搜索深度与超时）
 *   - 落子/悔棋（基于 Pela doMove + evaluate 引擎）
 *   - 胜负判定（方向连续计数法，严格五连）
 *   - 棋谱栈（MAX_MOVES=225，支持完整对局记录）
 * ================================================================
 */

#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "board.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ----------------------------------------------------------------
 * 难度等级
 * ---------------------------------------------------------------- */
typedef enum {
    DIFF_EASY   = 0,
    DIFF_MEDIUM = 1,
    DIFF_HARD   = 2
} difficulty_t;

/* ----------------------------------------------------------------
 * 游戏状态
 * ---------------------------------------------------------------- */
typedef enum {
    STATE_TITLE       = 0,  /* 标题画面 */
    STATE_DIFF_SELECT = 1,  /* 难度选择 */
    STATE_PLAYER_TURN = 2,  /* 玩家回合 */
    STATE_AI_THINKING = 3,  /* AI 思考中 */
    STATE_WIN         = 4,  /* 玩家胜利 */
    STATE_LOSE        = 5,  /* AI 胜利 */
    STATE_DRAW        = 6   /* 平局 */
} game_state_t;

/* ----------------------------------------------------------------
 * 棋谱栈条目
 * ---------------------------------------------------------------- */
typedef struct {
    int x, y;      /* 落子坐标 */
    int player;    /* 1=玩家, 2=AI */
} move_record_t;

/* ----------------------------------------------------------------
 * 游戏接口
 * ---------------------------------------------------------------- */

/** 初始化游戏（设置难度，重置棋盘） */
void game_init(difficulty_t diff);

/** 获取当前游戏状态 */
game_state_t game_get_state(void);

/** 获取当前难度 */
difficulty_t game_get_difficulty(void);

/** 玩家落子: 返回 0=成功, -1=非法, 1=胜利, 2=平局 */
int game_player_move(int x, int y);

/** AI 落子: 返回落子坐标（通过 out 参数），0=成功, -1=失败 */
int game_ai_move(int *out_x, int *out_y);

/** 悔棋：撤销 AI 步 + 玩家步，返回 0=成功, -1=无法悔棋 */
int game_undo(void);

/** 检查是否五连 */
int game_check_win(int x, int y);

/** 检查是否平局（棋盘已满） */
int game_check_draw(void);

/** 获取棋谱栈深度 */
int game_move_count(void);

/** 获取棋谱栈中某步记录 */
const move_record_t *game_get_move(int index);

/** 设置游戏状态（UI 用） */
void game_set_state(game_state_t state);

/** 开始新游戏（重置） */
void game_restart(void);

#ifdef __cplusplus
}
#endif

#endif /* GAME_H */
