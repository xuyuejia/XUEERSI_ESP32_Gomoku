/**
 * ================================================================
 * game.cpp — 五子棋游戏逻辑层实现（中文注释版）
 * ================================================================
 *
 * 【依赖】board.h、evaluate.h、ai_bridge.h
 * 【创建日期】2026-06-25  |  【最后修改】2026-06-27
 *
 * 核心逻辑：
 *   1. 状态机：STATE_PLAYER_TURN ↔ STATE_AI_THINKING → WIN/LOSE/DRAW
 *   2. 落子：Square() 设 z 值 → evaluate() 增量评估 → 入棋谱栈
 *   3. 胜负判定：从落子点向 4 方向统计连续同色子数 ≥ 5
 *   4. 棋谱栈：move_record_t[225]，支持悔棋（pop 两步）
 * ================================================================
 */

#include <string.h>
#include "game.h"
#include "ai_bridge.h"
#include "evaluate.h"
#include "evaluate.h"

#ifdef TESTING
#else
  #include "esp_log.h"
#endif

#ifndef TESTING
  static const char *TAG = "GAME";
#else
  #define TAG "GAME"
#endif

/* ================================================================
 * 游戏状态
 * ================================================================ */
static game_state_t  g_state      = STATE_TITLE;
static difficulty_t  g_difficulty = DIFF_MEDIUM;

/* 棋谱栈 */
#define MAX_MOVES 225  /* 15×15 最多 225 手 */
static move_record_t g_moves[MAX_MOVES];
static int           g_move_count = 0;

/* ================================================================
 * game_init — 初始化新游戏
 * ================================================================ */
void game_init(difficulty_t diff)
{
    g_difficulty = diff;
    g_state      = STATE_PLAYER_TURN;
    g_move_count = 0;
    memset(g_moves, 0, sizeof(g_moves));

    /* 重置棋盘状态（不重新分配内存） */
    board_reset();

    /* 重置 AI 搜索状态 */
    terminateAI = 0;
    depth       = 4;
    attackDone = defendDone = defendDone1 = testDone = false;
    depthReached = false;
    carefulAttack = carefulDefend = false;

#ifndef TESTING
    ESP_LOGI(TAG, "新游戏开始 — 难度: %s",
             diff == DIFF_EASY   ? "初级" :
             diff == DIFF_MEDIUM ? "中级" : "高级");
#endif
}

/* ================================================================
 * game_get_state / game_get_difficulty
 * ================================================================ */
game_state_t game_get_state(void)   { return g_state; }
difficulty_t game_get_difficulty(void) { return g_difficulty; }
void game_set_state(game_state_t s) { g_state = s; }

/* ================================================================
 * game_player_move — 玩家落子
 *
 * 返回:  0=成功（轮到 AI）
 *       -1=非法（已占用/越界/非玩家回合）
 *        1=玩家胜利
 *        2=平局
 * ================================================================ */
int game_player_move(int x, int y)
{
    if (g_state != STATE_PLAYER_TURN) return -1;

    /* 边界检查 */
    if (x < 0 || x >= 15 || y < 0 || y >= 15) return -1;

    Psquare p = Square(x, y);
    if (!p || p->z != 0) return -1;  /* 已占用或越界 */

    /* 执行落子 */
    p->z = 1;  /* 玩家=1 */
    moves++;
    evaluate(p);
    lastMove = p;

    /* 记录棋谱 */
    g_moves[g_move_count].x      = x;
    g_moves[g_move_count].y      = y;
    g_moves[g_move_count].player = 1;
    g_move_count++;

    /* 胜负判定 */
    if (game_check_win(x, y)) {
        g_state = STATE_WIN;
        return 1;
    }
    if (game_check_draw()) {
        g_state = STATE_DRAW;
        return 2;
    }

    /* 切换为 AI 回合 */
    g_state = STATE_AI_THINKING;
    return 0;
}

/* ================================================================
 * game_ai_move — AI 落子
 *
 * 调用 Pela 搜索引擎找到最佳着法。
 * 返回: 0=成功（轮到玩家）, -1=失败
 * ================================================================ */
int game_ai_move(int *out_x, int *out_y)
{
    if (g_state != STATE_AI_THINKING) return -1;

    /* 调用 AI 桥接层 */
    int r = ai_find_best_move(g_difficulty, out_x, out_y);
    if (r != 0) {
        g_state = STATE_PLAYER_TURN;
        return -1;
    }

    /* 执行落子 */
    Psquare p = Square(*out_x, *out_y);
    if (!p || p->z) return -1;
    p->z = 2;
    moves++;
    evaluate(p);
    lastMove = p;

    /* 记录棋谱 */
    g_moves[g_move_count].x      = *out_x;
    g_moves[g_move_count].y      = *out_y;
    g_moves[g_move_count].player = 2;
    g_move_count++;

    if (game_check_win(*out_x, *out_y)) { g_state = STATE_LOSE;  return 0; }
    if (game_check_draw())              { g_state = STATE_DRAW;  return 0; }
    g_state = STATE_PLAYER_TURN;
    return 0;
}

/* ================================================================
 * game_undo — 悔棋（撤销 AI 步 + 玩家步）
 *
 * 返回: 0=成功, -1=无法悔棋（棋谱不足）
 * ================================================================ */
int game_undo(void)
{
    /* 至少需要撤销 2 步（AI + 玩家） */
    if (g_move_count < 2) return -1;

    /* 撤销 AI 步 */
    g_move_count--;
    move_record_t *m = &g_moves[g_move_count];
    Psquare p = Square(m->x, m->y);
    if (p && p->z) {
        p->z = 0;
        moves--;
        evaluate(p);
    }

    /* 撤销玩家步 */
    g_move_count--;
    m = &g_moves[g_move_count];
    p = Square(m->x, m->y);
    if (p && p->z) {
        p->z = 0;
        moves--;
        evaluate(p);
    }

    lastMove = nullptr;
    g_state = STATE_PLAYER_TURN;

#ifndef TESTING
    ESP_LOGI(TAG, "悔棋完成 — 剩余 %d 手", g_move_count);
#endif
    return 0;
}

/* ================================================================
 * game_check_win — 五连判定
 *
 * 检查坐标 (x,y) 处是否形成五连。
 * 利用 Pela 的评估系统: h[player].pv >= H4 即五连。
 * ================================================================ */
int game_check_win(int x, int y)
{
    Psquare p = Square(x, y);
    if (!p || p->z == 0) return 0;

    int piece = p->z;
    static const int dx[] = {1, 0, 1, 1};
    static const int dy[] = {0, 1, 1, -1};

    for (int d = 0; d < 4; d++) {
        int cnt = 1;
        for (int i = 1; i < 5; i++) {
            Psquare q = Square(x + dx[d]*i, y + dy[d]*i);
            if (!q || q->z != piece) break;
            cnt++;
        }
        for (int i = 1; i < 5; i++) {
            Psquare q = Square(x - dx[d]*i, y - dy[d]*i);
            if (!q || q->z != piece) break;
            cnt++;
        }
        if (cnt >= 5) return 1;
    }
    return 0;
}

/* ================================================================
 * game_check_draw — 平局判定
 * ================================================================ */
int game_check_draw(void)
{
    return (moves >= MAX_MOVES) ? 1 : 0;
}

/* ================================================================
 * 棋谱访问
 * ================================================================ */
int game_move_count(void)              { return g_move_count; }
const move_record_t *game_get_move(int i) {
    return (i >= 0 && i < g_move_count) ? &g_moves[i] : nullptr;
}

/* ================================================================
 * game_restart — 重新开始
 * ================================================================ */
void game_restart(void)
{
    game_init(g_difficulty);
}
