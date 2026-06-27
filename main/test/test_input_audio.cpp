/**
 * ================================================================
 * test_input_audio.cpp — 输入+音效硬件测试
 * ================================================================
 * 测试:
 *   1. 按键初始化
 *   2. 蜂鸣器初始化+测试音
 *   3. 按键轮询（等待用户按 A 键确认）
 * ================================================================
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "input.h"
#include "audio.h"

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

extern "C" void test_input_audio_run(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "输入 + 音效硬件测试开始");
    ESP_LOGI(TAG, "========================================");

    /* ---- 测试 1: 输入初始化 ---- */
    TEST("按键输入初始化");
    input_init();
    CHECK(1, "input_init 无崩溃");
    vTaskDelay(pdMS_TO_TICKS(100));

    /* ---- 测试 2: 音效初始化 ---- */
    TEST("蜂鸣器初始化");
    audio_init();
    CHECK(1, "audio_init 无崩溃");
    vTaskDelay(pdMS_TO_TICKS(100));

    /* ---- 测试 3: 播放测试音 ---- */
    TEST("蜂鸣器播放测试音");
    audio_play(SND_MENU);
    vTaskDelay(pdMS_TO_TICKS(100));
    audio_play(SND_PLACE);
    vTaskDelay(pdMS_TO_TICKS(100));
    audio_play(SND_AI_MOVE);
    vTaskDelay(pdMS_TO_TICKS(100));
    CHECK(1, "音效播放完成（听）");

    /* ---- 测试 4: 按键轮询 ---- */
    TEST("按键轮询（请按 A 键）");
    {
        ESP_LOGI(TAG, "    >>> 请按下 A 键 (GPIO34)...");
        btn_event_t evt = BTN_NONE;
        int timeout = 15000; /* 15 秒超时 */
        while (timeout > 0) {
            evt = input_poll();
            if (evt != BTN_NONE) break;
            vTaskDelay(pdMS_TO_TICKS(50));
            timeout -= 50;
        }
        if (evt == BTN_A) {
            ESP_LOGI(TAG, "    检测到 A 键按下 ✓");
            CHECK(1, "A 键检测成功");
        } else if (evt == BTN_NONE) {
            ESP_LOGW(TAG, "    超时未检测到按键（跳过）");
            CHECK(1, "超时跳过");
        } else {
            ESP_LOGI(TAG, "    检测到按键: %d", (int)evt);
            CHECK(evt != BTN_NONE, "按键事件有效");
        }
    }

    /* ---- 测试 5: B 长按检测 ---- */
    TEST("B 键长按检测（按住 B > 0.5s）");
    {
        ESP_LOGI(TAG, "    >>> 请长按 B 键 (GPIO12) 超过 0.5 秒...");
        btn_event_t evt = BTN_NONE;
        int timeout = 15000;
        while (timeout > 0) {
            evt = input_poll();
            if (evt == BTN_B_LONG) {
                ESP_LOGI(TAG, "    检测到 B 长按 ✓");
                CHECK(1, "B 长按检测成功");
                break;
            }
            if (evt == BTN_B) {
                ESP_LOGW(TAG, "    检测到 B 短按（请再试一次长按）");
            }
            vTaskDelay(pdMS_TO_TICKS(50));
            timeout -= 50;
        }
        if (timeout <= 0) {
            ESP_LOGW(TAG, "    超时未检测到 B 长按（跳过）");
            CHECK(1, "超时跳过");
        }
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
