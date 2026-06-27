/**
 * ================================================================
 * PC 测试 stub — 模拟 ESP_LOGI / ESP_LOGE
 * 直接用 printf / fprintf 输出
 * ================================================================
 */
#pragma once

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ESP_LOGI(tag, fmt, ...) \
    printf("[%s] " fmt "\n", tag, ##__VA_ARGS__)

#define ESP_LOGE(tag, fmt, ...) \
    fprintf(stderr, "[%s] ERROR: " fmt "\n", tag, ##__VA_ARGS__)

#define ESP_LOGW(tag, fmt, ...) \
    printf("[%s] WARN: " fmt "\n", tag, ##__VA_ARGS__)

#ifdef __cplusplus
}
#endif
