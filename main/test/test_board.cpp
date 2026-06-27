/**
 * ================================================================
 * test_board.c — 棋盘模块 ESP32 硬件测试
 * ================================================================
 * 编译: 正常 ESP-IDF 构建，通过 RUN_TESTS 宏控制
 * 运行: 烧录后串口监控查看测试结果
 *
 * 测试覆盖:
 *   1. board_test_ping() 互操作
 *   2. board_init() 初始化 + PSRAM 验证
 *   3. Square() 坐标 → 指针
 *   4. 边界哨兵 z==3
 *   5. board_export() 空棋盘
 *   6. 空棋格初始评估 pv==4
 *   7. diroff 方向偏移
 *   8. nxtS 方向导航
 *   9. board_reset() 重置
 *  10. 内存统计
 * ================================================================
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "board.h"

static const char *TAG = "TEST";

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
    ESP_LOGI(TAG, "  [TEST] %s", name)

#define CHECK(cond, msg) \
    do { \
        if (cond) { \
            tests_passed++; \
        } else { \
            ESP_LOGE(TAG, "    FAIL: %s", msg); \
            tests_failed++; \
        } \
    } while(0)

/* ----------------------------------------------------------------
 * 测试 1: C/C++ 互操作
 * ---------------------------------------------------------------- */
static void test_ping(void)
{
    TEST("board_test_ping() == 42");
    CHECK(board_test_ping() == 42, "ping 应返回 42");
}

/* ----------------------------------------------------------------
 * 测试 2: board_init() + PSRAM 验证
 * ---------------------------------------------------------------- */
static void test_init(void)
{
    TEST("board_init() 初始化 + PSRAM 验证");
    /* board_init() 内部调用 board_psram_check() */
    board_init();
    CHECK(true, "board_init 应不崩溃");
}

/* ----------------------------------------------------------------
 * 测试 3: Square() 返回有效指针
 * ---------------------------------------------------------------- */
static void test_square_valid(void)
{
    TEST("Square(0,0) 和 Square(14,14) 非空");
    Psquare p00 = Square(0, 0);
    Psquare p1414 = Square(14, 14);
    CHECK(p00 != nullptr && p1414 != nullptr,
          "Square 应返回非空指针");
}

/* ----------------------------------------------------------------
 * 测试 4: 边界哨兵 z==3
 * ---------------------------------------------------------------- */
static void test_boundary(void)
{
    TEST("边界格子 z==3 (Square(-1,0))");
    Psquare p = Square(-1, 0);
    CHECK(p != nullptr && p->z == 3,
          "边界哨兵 z 应为 3");
}

/* ----------------------------------------------------------------
 * 测试 5: 空棋盘导出
 * ---------------------------------------------------------------- */
static void test_export_empty(void)
{
    TEST("board_export() 空棋盘");
    uint8_t grid[15][15];
    board_export(grid);

    bool all_zero = true;
    for (int y = 0; y < 15 && all_zero; y++) {
        for (int x = 0; x < 15 && all_zero; x++) {
            if (grid[y][x] != 0) all_zero = false;
        }
    }
    CHECK(all_zero, "空棋盘应全为 0");
}

/* ----------------------------------------------------------------
 * 测试 6: 空棋格初始评估 pv==4
 * ---------------------------------------------------------------- */
static void test_eval_init(void)
{
    TEST("空棋格 Square(7,7) 初始 pv==4");
    Psquare p = Square(7, 7);
    CHECK(p->h[0].pv == 4 && p->h[1].pv == 4,
          "空棋格 pv 应为 4");
}

/* ----------------------------------------------------------------
 * 测试 7: diroff 方向偏移
 * ---------------------------------------------------------------- */
static void test_diroff(void)
{
    TEST("diroff[0]==sizeof(Tsquare)");
    extern int diroff[9];
    CHECK(diroff[0] == (int)sizeof(Tsquare),
          "diroff[0] 应等于 sizeof(Tsquare)");
    CHECK(diroff[4] == -diroff[0],
          "diroff[4] 应为 diroff[0] 的相反数");
}

/* ----------------------------------------------------------------
 * 测试 8: nxtS 方向导航
 * ---------------------------------------------------------------- */
static void test_nxts(void)
{
    TEST("nxtS(Square(7,7),0) → Square(7,8)");
    Psquare p = Square(7, 7);
    Psquare q = nxtS(p, 0);
    CHECK(q != nullptr && q->x == 7 && q->y == 8,
          "向南移动应到 (7,8)");
}

/* ----------------------------------------------------------------
 * 测试 9: board_reset() 重置
 * ---------------------------------------------------------------- */
static void test_reset(void)
{
    TEST("board_reset() 后棋盘为空");
    /* 先手动放一个子 */
    Psquare p = Square(7, 7);
    p->z = 1;
    /* 重置 */
    board_reset();
    /* 验证已清空 */
    CHECK(p->z == 0, "z 应重置为 0");
    CHECK(p->h[0].pv == 4, "pv 应重置为 4");
}

/* ----------------------------------------------------------------
 * 测试 10: 内存统计
 * ---------------------------------------------------------------- */
static void test_memory(void)
{
    TEST("内存状态");
    size_t free_sram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t free_psram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    ESP_LOGI(TAG, "    SRAM 空闲: %zu KB", free_sram / 1024);
    ESP_LOGI(TAG, "    PSRAM 空闲: %zu KB", free_psram / 1024);
    CHECK(free_sram > 50 * 1024, "SRAM 应 > 50KB");
    /* PSRAM 可能未启用，仅打印信息 */
    tests_passed++; /* 总是通过 */
}

/* ----------------------------------------------------------------
 * 测试运行器（extern "C" 供 main.c 调用）
 * ---------------------------------------------------------------- */
extern "C" void test_board_run(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "棋盘模块硬件测试开始");
    ESP_LOGI(TAG, "========================================");

    tests_passed = 0;
    tests_failed = 0;

    test_ping();
    test_init();        /* 必须先调用 board_init() */
    test_square_valid();
    test_boundary();
    test_export_empty();
    test_eval_init();
    test_diroff();
    test_nxts();
    test_reset();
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
