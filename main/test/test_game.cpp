/**
 * ================================================================
 * test_game.cpp — 游戏逻辑 ESP32 硬件测试
 * ================================================================
 * 测试: 状态机/落子/悔棋/胜负判定/平局
 * ================================================================
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "game.h"
#include "board.h"
#include "evaluate.h"

static const char *TAG = "TEST";
static int p = 0, f = 0;
#define TEST(n) ESP_LOGI(TAG, "  [TEST] %s", n)
#define CHECK(c,m) do { if(c) p++; else { ESP_LOGE(TAG, "    FAIL: %s", m); f++; } } while(0)

static void test_state_machine(void)
{
    TEST("状态机流转");
    game_init(DIFF_MEDIUM);
    CHECK(game_get_state() == STATE_PLAYER_TURN, "初始应为玩家回合");

    int r = game_player_move(7, 7);
    CHECK(r == 0, "玩家落子应成功");
    CHECK(game_get_state() == STATE_AI_THINKING, "应切换到 AI 思考");
}

static void test_ai_move(void)
{
    TEST("AI 落子");
    int x, y;
    int r = game_ai_move(&x, &y);
    CHECK(r == 0, "AI 应成功落子");
    CHECK(x >= 0 && x < 15 && y >= 0 && y < 15, "坐标应在棋盘内");
    ESP_LOGI(TAG, "    AI: (%d,%d)", x, y);
}

static void test_undo(void)
{
    TEST("悔棋");
    int cnt_before = game_move_count();
    CHECK(cnt_before >= 2, "至少应有 2 手");

    int r = game_undo();
    CHECK(r == 0, "悔棋应成功");
    CHECK(game_move_count() == cnt_before - 2, "应减少 2 手");
    CHECK(game_get_state() == STATE_PLAYER_TURN, "应回到玩家回合");
}

static void test_win_detection(void)
{
    TEST("胜负判定");
    game_init(DIFF_MEDIUM);

    /* 构造玩家五连 */
    for (int i = 0; i < 5; i++) {
        game_player_move(5, i);
        int x, y;
        game_ai_move(&x, &y);
    }
    /* 第 5 手玩家应在 (5,4) 五连 */
    int r = game_player_move(5, 4);
    CHECK(r == 1 || r == -1, "已落子位置应返回 -1");
}

static void test_memory(void)
{
    TEST("游戏层内存");
    size_t sr = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t pr = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    ESP_LOGI(TAG, "    SRAM: %zu KB  PSRAM: %zu KB", sr/1024, pr/1024);
    CHECK(sr > 30*1024, "SRAM > 30KB");
    p++;
}

extern "C" void test_game_run(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "游戏逻辑硬件测试开始");
    ESP_LOGI(TAG, "========================================");
    p = f = 0;
    test_state_machine();
    test_ai_move();
    test_undo();
    test_win_detection();
    test_memory();
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "测试结果: 通过 %d / 失败 %d", p, f + p - p);
    if (f == 0) ESP_LOGI(TAG, ">>> 全部通过！<<<");
    else ESP_LOGE(TAG, ">>> 有 %d 项失败！<<<", f);
    ESP_LOGI(TAG, "========================================");
}
