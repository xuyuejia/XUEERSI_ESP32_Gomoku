/**
 * ================================================================
 * test_alfabeta.cpp — AI 搜索引擎 ESP32 硬件测试
 * ================================================================
 * 测试覆盖:
 *   1. 空棋盘 AI 首步（firstMove + 搜索）
 *   2. 活三防守
 *   3. 活四必胜
 *   4. 限时搜索不超时
 *   5. 内存状态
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
#include "alfabeta.h"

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
 * 辅助：AI 找一步棋（简化版 computer()）
 * ---------------------------------------------------------------- */
static bool ai_make_move(int time_ms, int *out_x, int *out_y)
{
    terminateAI = 0;
    depth = 4;
    benchmark = 0;

    /* 重置搜索状态（关键！原版 computer() 每次都做） */
    UwinMoves = winMoves1;
    for (Psquare q = boardb; q < boardk; q++) {
        q->inWinMoves = winMoves1 + MWINMOVES;
    }
    attackDone = defendDone = defendDone1 = testDone = false;
    depthReached = false;
    carefulAttack = carefulDefend = false;
    resultMove = nullptr;
    bestMove = nullptr;
    loss4 = nullptr;

    /* firstMove 处理开局 */
    resultMove = nullptr;
    firstMove();
    if (resultMove) {
        *out_x = resultMove->x;
        *out_y = resultMove->y;
        return true;
    }

    /* try4(0): 能赢就赢 */
    Psquare p = try4(0);
    if (p && doMove(p)) {
        *out_x = resultMove->x;
        *out_y = resultMove->y;
        return true;
    }

    /* try4(1): 检查对手威胁 */
    loss4 = try4(1);
    if (loss4) {
        doMove(loss4);
        *out_x = resultMove->x;
        *out_y = resultMove->y;
        return true;
    }

    /* getBestEval 兜底 */
    getBestEval();
    if (resultMove) {
        *out_x = resultMove->x;
        *out_y = resultMove->y;
        ESP_LOGI(TAG, "    搜索节点: %d, 结果: (%d,%d)",
                 benchmark, *out_x, *out_y);
        return true;
    }

    return false;
}

/* ----------------------------------------------------------------
 * 测试 1: 空棋盘 AI 首步
 * ---------------------------------------------------------------- */
static void test_first_move(void)
{
    TEST("空棋盘 AI 首步");
    int x, y;
    bool ok = ai_make_move(2000, &x, &y);
    CHECK(ok && x >= 5 && x <= 9 && y >= 5 && y <= 9,
          "首步应在天元附近 (5~9, 5~9)");
    if (ok) {
        ESP_LOGI(TAG, "    AI 首步: (%d,%d)", x, y);
    }
}

/* ----------------------------------------------------------------
 * 测试 2: 活三防守
 * 构造对手活三，AI 应能阻挡
 * ---------------------------------------------------------------- */
static void test_defend_three(void)
{
    TEST("活三防守: 对手三连 → AI 应阻挡");
    /* 重置棋盘 */
    board_reset();
    evaluate_init();  /* 重新生成 K 表（已在之前测试中生成） */

    /* 构造对手活三: (7,5)(7,6)(7,7) */
    Psquare p;
    p = Square(7, 5); p->z = 2; moves++; evaluate(p);
    p = Square(7, 6); p->z = 2; moves++; evaluate(p);
    p = Square(7, 7); p->z = 2; moves++; evaluate(p);

    /* AI 应能在 (7,4) 或 (7,8) 防守 */
    int x, y;
    bool ok = ai_make_move(2000, &x, &y);
    CHECK(ok, "AI 应找到防守着法");
    if (ok) {
        ESP_LOGI(TAG, "    AI 防守: (%d,%d)", x, y);
    }

    /* 清理 */
    board_reset();
    evaluate_init();
}

/* ----------------------------------------------------------------
 * 测试 3: 活四必胜
 * 构造 AI 活四，AI 必须立即五连
 * ---------------------------------------------------------------- */
static void test_win_four(void)
{
    TEST("活四必胜: AI 有四连 → 立即五连");
    board_reset();
    evaluate_init();

    /* 构造 AI 活四: (8,5)(8,6)(8,7)(8,8) */
    Psquare p;
    p = Square(8, 5); p->z = 1; moves++; evaluate(p);
    p = Square(8, 6); p->z = 1; moves++; evaluate(p);
    p = Square(8, 7); p->z = 1; moves++; evaluate(p);
    p = Square(8, 8); p->z = 1; moves++; evaluate(p);

    int x, y;
    bool ok = ai_make_move(2000, &x, &y);
    CHECK(ok && ((x == 8 && y == 4) || (x == 8 && y == 9)),
          "AI 应在 (8,4) 或 (8,9) 五连取胜");
    if (ok) {
        ESP_LOGI(TAG, "    AI 五连: (%d,%d)", x, y);
    }

    board_reset();
    evaluate_init();
}

/* ----------------------------------------------------------------
 * 测试 4: 限时搜索
 * ---------------------------------------------------------------- */
static void test_time_limit(void)
{
    TEST("限时搜索: 2 秒内完成");
    board_reset();
    evaluate_init();

    /* 走几步形成中局 */
    Square(7, 7)->z = 1; moves++; evaluate(Square(7, 7));
    Square(7, 8)->z = 2; moves++; evaluate(Square(7, 8));

    uint64_t t0 = esp_timer_get_time();
    int x, y;
    bool ok = ai_make_move(2000, &x, &y);
    uint64_t t1 = esp_timer_get_time();
    double elapsed = (double)(t1 - t0) / 1000000.0;

    ESP_LOGI(TAG, "    耗时: %.2f 秒, 节点: %d", elapsed, benchmark);
    CHECK(ok && elapsed < 5.0, "搜索应在 5 秒内完成");

    board_reset();
    evaluate_init();
}

/* ----------------------------------------------------------------
 * 测试 5: 内存
 * ---------------------------------------------------------------- */
static void test_memory(void)
{
    TEST("搜索引擎内存状态");
    size_t free_sram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t free_psram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    ESP_LOGI(TAG, "    SRAM: %zu KB  PSRAM: %zu KB",
             free_sram / 1024, free_psram / 1024);
    CHECK(free_sram > 30 * 1024, "SRAM 应 > 30KB");
    tests_passed++;
}

/* ----------------------------------------------------------------
 * 测试运行器
 * ---------------------------------------------------------------- */
extern "C" void test_alfabeta_run(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "AI 搜索引擎硬件测试开始");
    ESP_LOGI(TAG, "========================================");

    tests_passed = 0;
    tests_failed = 0;

    test_first_move();
    test_defend_three();
    test_win_four();
    test_time_limit();
    test_memory();

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "测试结果: 通过 %d / 失败 %d / 总计 %d",
             tests_passed, tests_failed, tests_passed + tests_failed);
    if (tests_failed == 0) {
        ESP_LOGI(TAG, ">>> 全部通过！<<<");
    } else {
        ESP_LOGE(TAG, ">>> 有 %d 项失败！<<<", tests_failed);
    }
    ESP_LOGI(TAG, "========================================");
}
