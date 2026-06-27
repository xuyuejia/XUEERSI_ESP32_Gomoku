/**
 * ================================================================
 * test_ipc.cpp — 双核 IPC 框架 ESP32 硬件测试
 * ================================================================
 * 测试覆盖:
 *   1. IPC 初始化（队列+任务创建）
 *   2. 单步请求-响应（同步等待）
 *   3. 多步连续请求（稳定性）
 *   4. AI 重置
 *   5. 多步 + 完整 AI 搜索（MEDIUM 难度）
 * ================================================================
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "board.h"
#include "ipc.h"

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

extern "C" void test_ipc_run(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "双核 IPC 框架硬件测试开始");
    ESP_LOGI(TAG, "========================================");

    /* ---- 测试 1: IPC 初始化 ---- */
    TEST("IPC 初始化（队列+任务）");
    {
        /* 先确保棋盘已初始化 */
        board_init();

        /* ipc_init 创建队列和 AI 任务 */
        ipc_init();

        CHECK(ai_queue != NULL, "请求队列创建成功");
        CHECK(ai_result_queue != NULL, "结果队列创建成功");

        /* 给 AI 任务一点时间启动 */
        vTaskDelay(pdMS_TO_TICKS(100));
        ESP_LOGI(TAG, "    队列句柄: req=%p, resp=%p",
                 (void*)ai_queue, (void*)ai_result_queue);
    }

    /* ---- 测试 2: AI 重置 ---- */
    TEST("AI 状态重置");
    {
        /* 先确保棋盘不是开局状态 */
        Psquare sq = Square(7, 7);
        if (sq) doMove(sq);

        /* 发送重置命令 */
        ai_request_t req = { .cmd = AI_CMD_RESET, .difficulty = DIFF_EASY };
        xQueueReset(ai_result_queue);
        CHECK(xQueueSend(ai_queue, &req, pdMS_TO_TICKS(200)) == pdTRUE,
              "发送重置命令成功");

        ai_response_t resp;
        CHECK(xQueueReceive(ai_result_queue, &resp, pdMS_TO_TICKS(5000)) == pdTRUE,
              "收到重置响应");
        CHECK(resp.success == 0, "重置成功");
    }

    /* ---- 测试 3: 单步请求 EASY ---- */
    TEST("IPC 单步 AI 搜索 (EASY)");
    {
        board_reset();
        int x = -1, y = -1;
        int64_t t0 = esp_timer_get_time();
        int ret = ipc_ai_find_move(DIFF_EASY, &x, &y, 3000);
        int64_t elapsed = (esp_timer_get_time() - t0) / 1000;

        CHECK(ret == 0, "IPC AI 搜索返回成功");
        CHECK(x >= 0 && x < 15 && y >= 0 && y < 15,
              "落子坐标在棋盘范围内");
        ESP_LOGI(TAG, "    IPC EASY: (%d,%d), 耗时=%lld ms", x, y, elapsed);
        CHECK(elapsed <= 4000, "EASY 不超时");
    }

    /* ---- 测试 4: 单步请求 MEDIUM ---- */
    TEST("IPC 单步 AI 搜索 (MEDIUM)");
    {
        board_reset();
        int x = -1, y = -1;
        int ret = ipc_ai_find_move(DIFF_MEDIUM, &x, &y, 5000);

        CHECK(ret == 0, "IPC MEDIUM 搜索成功");
        CHECK(x >= 0 && x < 15 && y >= 0 && y < 15,
              "MEDIUM 落子有效");
        ESP_LOGI(TAG, "    IPC MEDIUM: (%d,%d)", x, y);
    }

    /* ---- 测试 5: 连续 3 步搜索 ---- */
    TEST("IPC 连续 3 步搜索");
    {
        board_reset();
        int ok = 1;
        for (int i = 0; i < 3 && ok; i++) {
            int x = -1, y = -1;
            if (ipc_ai_find_move(DIFF_EASY, &x, &y, 3000) != 0) {
                ok = 0; break;
            }
            if (x < 0 || x >= 15 || y < 0 || y >= 15) {
                ok = 0; break;
            }
            /* 模拟落子 */
            Psquare sq = Square(x, y);
            if (sq) doMove(sq);
            ESP_LOGI(TAG, "    第 %d 步: (%d,%d)", i + 1, x, y);
        }
        CHECK(ok == 1, "3 步连续搜索无异常");
    }

    /* ---- 测试 6: 队列非阻塞检查 ---- */
    TEST("队列状态检查");
    {
        /* 请求队列应为空（上一步已消费） */
        UBaseType_t req_avail = uxQueueMessagesWaiting(ai_queue);
        UBaseType_t resp_avail = uxQueueMessagesWaiting(ai_result_queue);
        ESP_LOGI(TAG, "    队列积压: req=%u, resp=%u", req_avail, resp_avail);
        CHECK(req_avail == 0, "请求队列已清空");
        /* 结果队列可能有残留，但不影响下一步 */
    }

    /* ---- 测试 7: 释放 IPC 资源 ---- */
    TEST("IPC 资源释放");
    {
        ipc_deinit();
        CHECK(ai_queue == NULL, "请求队列已删除");
        CHECK(ai_result_queue == NULL, "结果队列已删除");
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
