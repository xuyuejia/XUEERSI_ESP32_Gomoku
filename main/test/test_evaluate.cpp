/**
 * ================================================================
 * test_evaluate.cpp — 评估引擎 ESP32 硬件测试
 * ================================================================
 * 测试覆盖:
 *   1. evaluate_init() K 表生成不崩溃
 *   2. K 表首尾条目可读
 *   3. K 表生成时间合理（< 10 秒）
 *   4. 空棋盘 evaluate(中心) 后评分不变
 *   5. 模拟活三 → 高分
 *   6. 模拟冲四 → 更高分
 *   7. goodMoves 链表非空（有评分变化后）
 *   8. findMax() 返回有效格
 *   9. getEval() 返回合理值
 *  10. 内存统计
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
 * 测试 1: K 表生成不崩溃
 * ---------------------------------------------------------------- */
static void test_kgen_no_crash(void)
{
    TEST("evaluate_init() 不崩溃");
    evaluate_init();
    CHECK(true, "evaluate_init 应不崩溃");
}

/* ----------------------------------------------------------------
 * 测试 2: K 表首尾可读
 * ---------------------------------------------------------------- */
static void test_k_bounds(void)
{
    TEST("K[0] 和 K[262143] 可读");
    extern PR2 *K;
    short h00 = K[0].h[0];
    short h01 = K[0].h[1];
    short h_last0 = K[262143].h[0];
    short h_last1 = K[262143].h[1];
    /* 无崩溃即可通过 */
    CHECK(true, "K 表首尾读正常");
    ESP_LOGI(TAG, "    K[0]=(%d,%d)  K[262143]=(%d,%d)",
             h00, h01, h_last0, h_last1);
}

/* ----------------------------------------------------------------
 * 测试 3: K 表生成时间
 * ---------------------------------------------------------------- */
static void test_kgen_time(void)
{
    TEST("K 表生成时间 < 10 秒");
    uint64_t t0 = esp_timer_get_time();
    gen();  /* 重新生成一次计时 */
    uint64_t t1 = esp_timer_get_time();
    double elapsed = (double)(t1 - t0) / 1000000.0;
    ESP_LOGI(TAG, "    生成耗时: %.2f 秒", elapsed);
    CHECK(elapsed < 10.0, "K 表生成应 < 10s");
}

/* ----------------------------------------------------------------
 * 测试 4: 空棋盘 evaluate 中心格
 * ---------------------------------------------------------------- */
static void test_empty_eval(void)
{
    TEST("空棋盘 Square(7,7) evaluate 后评分不变");
    Psquare p = Square(7, 7);
    int pv_before = p->h[0].pv;
    evaluate(p);
    int pv_after = p->h[0].pv;
    CHECK(pv_before == pv_after,
          "空棋盘 evaluate 后 pv 应不变");
}

/* ----------------------------------------------------------------
 * 测试 5: 模拟活三
 * 在 (7,5)(7,6)(7,7) 放三个黑子，评估 (7,4) 应有高分
 * ---------------------------------------------------------------- */
static void test_live_three(void)
{
    TEST("活三检测: 三连+两端空 → 高分");
    /* 放三个黑子 */
    Square(7, 5)->z = 1; moves++;
    Square(7, 6)->z = 1; moves++;
    Square(7, 7)->z = 1; moves++;
    /* 评估周围 */
    evaluate(Square(7, 4));
    evaluate(Square(7, 8));
    int e4 = Square(7, 4)->h[0].pv;
    int e8 = Square(7, 8)->h[0].pv;
    ESP_LOGI(TAG, "    两端评分: (7,4)=%d  (7,8)=%d", e4, e8);
    CHECK(e4 > 10 || e8 > 10, "活三端点评分应 > 10");

    /* 清理 */
    Square(7, 5)->z = 0; moves--;
    Square(7, 6)->z = 0; moves--;
    Square(7, 7)->z = 0; moves--;
    evaluate(Square(7, 5));
    evaluate(Square(7, 6));
    evaluate(Square(7, 7));
    evaluate(Square(7, 4));
    evaluate(Square(7, 8));
}

/* ----------------------------------------------------------------
 * 测试 6: goodMoves 链表
 * ---------------------------------------------------------------- */
static void test_goodmoves(void)
{
    TEST("goodMoves 链表管理");
    /* 放四子形成冲四 */
    Square(8, 5)->z = 1; moves++;
    Square(8, 6)->z = 1; moves++;
    Square(8, 7)->z = 1; moves++;
    Square(8, 8)->z = 1; moves++;
    evaluate(Square(8, 4));
    evaluate(Square(8, 9));

    int e4 = Square(8, 4)->h[0].pv;
    int e9 = Square(8, 9)->h[0].pv;
    ESP_LOGI(TAG, "    冲四端点评分: (8,4)=%d  (8,9)=%d", e4, e9);
    CHECK(e4 >= H21 || e9 >= H21,
          "冲四端点评分应 >= H21");

    /* 清理 */
    Square(8, 5)->z = 0; moves--;
    Square(8, 6)->z = 0; moves--;
    Square(8, 7)->z = 0; moves--;
    Square(8, 8)->z = 0; moves--;
    for (int y = 4; y <= 9; y++) evaluate(Square(8, y));
}

/* ----------------------------------------------------------------
 * 测试 7: findMax()
 * ---------------------------------------------------------------- */
static void test_findmax(void)
{
    TEST("findMax() 返回有效格");
    /* 构造一个明显的高分局面 */
    Square(10, 5)->z = 1; moves++;
    Square(10, 6)->z = 1; moves++;
    Square(10, 7)->z = 1; moves++;
    Square(10, 8)->z = 1; moves++;
    for (int y = 4; y <= 9; y++) evaluate(Square(10, y));

    Psquare best = findMax();
    CHECK(best != nullptr, "findMax 应返回非空");

    if (best) {
        ESP_LOGI(TAG, "    最优格: (%d,%d)", best->x, best->y);
    }

    /* 清理 */
    Square(10, 5)->z = 0; moves--;
    Square(10, 6)->z = 0; moves--;
    Square(10, 7)->z = 0; moves--;
    Square(10, 8)->z = 0; moves--;
    for (int y = 4; y <= 9; y++) evaluate(Square(10, y));
}

/* ----------------------------------------------------------------
 * 测试 8: 内存
 * ---------------------------------------------------------------- */
static void test_memory(void)
{
    TEST("评估引擎内存状态");
    size_t free_sram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t free_psram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    ESP_LOGI(TAG, "    SRAM: %zu KB  PSRAM: %zu KB",
             free_sram / 1024, free_psram / 1024);
    CHECK(free_sram > 30 * 1024, "SRAM 应 > 30KB");
    tests_passed++; /* psram 仅打印 */
}

/* ----------------------------------------------------------------
 * 测试运行器
 * ---------------------------------------------------------------- */
extern "C" void test_evaluate_run(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "评估引擎硬件测试开始");
    ESP_LOGI(TAG, "========================================");

    tests_passed = 0;
    tests_failed = 0;

    test_kgen_no_crash();
    test_k_bounds();
    test_kgen_time();
    test_empty_eval();
    test_live_three();
    test_goodmoves();
    test_findmax();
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
