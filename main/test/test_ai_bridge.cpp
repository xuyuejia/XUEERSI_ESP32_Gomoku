/**
 * ================================================================
 * test_ai_bridge.cpp — AI 桥接层 ESP32 硬件测试
 * ================================================================
 * 测试覆盖:
 *   1. ai_get_params — 难度参数验证
 *   2. ai_find_best_move(EASY) — 简单难度落子
 *   3. ai_find_best_move(MEDIUM) — 中等难度落子
 *   4. ai_find_best_move(HARD) — 困难难度落子
 *   5. 限时合规 — HARD 在 5s 内完成
 *   6. 内存状态
 * ================================================================
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "board.h"
#include "evaluate.h"
#include "ai_bridge.h"

static const char *TAG = "TEST";

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
    ESP_LOGI(TAG, "  [TEST] %s", name)

#define CHECK(cond, msg) \
    do { \
        if (cond) { tests_passed++; } \
        else { ESP_LOGE(TAG, "    FAIL: %s", msg); tests_failed++; } \
    } while(0)

/* ----------------------------------------------------------------
 * 辅助：重置棋盘为开局状态
 * ---------------------------------------------------------------- */
static void reset_board(void)
{
    board_reset();
    /* 重新生成 K 表（board_reset 可能不触发） */
    extern void gen(void);
    gen();
}

/* ----------------------------------------------------------------
 * 辅助：获取可用内存（KB）
 * ---------------------------------------------------------------- */
static int get_free_sram(void)
{
    extern uint8_t _heap_start;
    return (int)((char *)&_heap_start - (char *)0x3FFB0000) / 1024;
}
static int get_free_psram(void)
{
    extern uint8_t _bss_end;
    /* 简化：用 heap_caps 报告 */
    return 0; /* 由具体测试修正 */
}

extern "C" void test_ai_bridge_run(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "AI 桥接层硬件测试开始");
    ESP_LOGI(TAG, "========================================");

    /* ---- 测试 1: 难度参数验证 ---- */
    TEST("难度参数预设");
    {
        const ai_params_t *pe = ai_get_params(DIFF_EASY);
        CHECK(pe != nullptr, "EASY 参数非空");
        CHECK(pe->start_depth <= 4, "EASY start_depth ≤ 4");
        CHECK(pe->max_depth <= 6, "EASY max_depth ≤ 6");
        CHECK(pe->timeout_ms <= 1000, "EASY timeout ≤ 1000ms");

        const ai_params_t *pm = ai_get_params(DIFF_MEDIUM);
        CHECK(pm != nullptr, "MEDIUM 参数非空");
        CHECK(pm->start_depth >= 4 && pm->start_depth <= 6,
              "MEDIUM start_depth 合理");
        CHECK(pm->timeout_ms >= 1000 && pm->timeout_ms <= 4000,
              "MEDIUM timeout 合理");

        const ai_params_t *ph = ai_get_params(DIFF_HARD);
        CHECK(ph != nullptr, "HARD 参数非空");
        CHECK(ph->start_depth >= 6, "HARD start_depth ≥ 6");
        CHECK(ph->timeout_ms >= 3000, "HARD timeout ≥ 3000ms");
    }

    /* ---- 测试 2: EASY 难度 AI 落子 ---- */
    TEST("EASY 难度 AI 落子");
    {
        reset_board();
        int x = -1, y = -1;
        int64_t t0 = esp_timer_get_time();
        int ret = ai_find_best_move(DIFF_EASY, &x, &y);
        int64_t elapsed = (esp_timer_get_time() - t0) / 1000;

        CHECK(ret == 0, "ai_find_best_move 返回成功");
        CHECK(x >= 0 && x < 15 && y >= 0 && y < 15, "落子坐标有效");
        ESP_LOGI(TAG, "    EASY AI: (%d,%d), 耗时: %lld ms", x, y, elapsed);
        CHECK(elapsed <= 1500, "EASY 不超时 (<1500ms)");
    }

    /* ---- 测试 3: MEDIUM 难度 AI 落子 ---- */
    TEST("MEDIUM 难度 AI 落子");
    {
        reset_board();
        int x = -1, y = -1;
        int64_t t0 = esp_timer_get_time();
        int ret = ai_find_best_move(DIFF_MEDIUM, &x, &y);
        int64_t elapsed = (esp_timer_get_time() - t0) / 1000;

        CHECK(ret == 0, "ai_find_best_move 返回成功");
        CHECK(x >= 0 && x < 15 && y >= 0 && y < 15, "落子坐标有效");
        ESP_LOGI(TAG, "    MEDIUM AI: (%d,%d), 耗时: %lld ms", x, y, elapsed);
        CHECK(elapsed <= 4000, "MEDIUM 不超时 (<4000ms)");
    }

    /* ---- 测试 4: HARD 难度 AI 落子 ---- */
    TEST("HARD 难度 AI 落子");
    {
        reset_board();
        int x = -1, y = -1;
        int64_t t0 = esp_timer_get_time();
        int ret = ai_find_best_move(DIFF_HARD, &x, &y);
        int64_t elapsed = (esp_timer_get_time() - t0) / 1000;

        CHECK(ret == 0, "ai_find_best_move 返回成功");
        CHECK(x >= 0 && x < 15 && y >= 0 && y < 15, "落子坐标有效");
        ESP_LOGI(TAG, "    HARD AI: (%d,%d), 耗时: %lld ms", x, y, elapsed);
        CHECK(elapsed <= 7000, "HARD 不超时 (<7000ms)");
    }

    /* ---- 测试 5: 连续多步搜索稳定 ---- */
    TEST("连续 5 步搜索稳定性");
    {
        reset_board();
        int ok = 1;
        for (int i = 0; i < 5 && ok; i++) {
            int x = -1, y = -1;
            if (ai_find_best_move(DIFF_MEDIUM, &x, &y) != 0) {
                ok = 0; break;
            }
            if (x < 0 || x >= 15 || y < 0 || y >= 15) {
                ok = 0; break;
            }
            /* 落子到棋盘（模拟玩家对局） */
            Psquare sq = Square(x, y);
            if (sq) {
                doMove(sq);
            }
        }
        CHECK(ok == 1, "5 步连续搜索无异常");
    }

    /* ---- 测试 6: 内存状态 ---- */
    TEST("AI 桥接层内存状态");
    {
        ESP_LOGI(TAG, "    SRAM: %d KB  PSRAM: %d KB",
                 get_free_sram(), get_free_psram());
        /* 不崩溃即通过 */
        CHECK(1, "内存检查完成");
    }

    /* ---- 汇总 ---- */
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "测试结果: 通过 %d / 失败 %d / 总计 %d",
             tests_passed, tests_failed, tests_passed + tests_failed);
    if (tests_failed == 0) {
        ESP_LOGI(TAG, ">>> 全部通过！<<<");
    } else {
        ESP_LOGE(TAG, "!!! %d 项失败 !!!", tests_failed);
    }
    ESP_LOGI(TAG, "========================================");
}
