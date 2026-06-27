/**
 * ================================================================
 * PC 测试 stub — 模拟 FreeRTOS 基础 API
 * 用 C 标准库/平台 API 替代
 * ================================================================
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** tick 周期 1ms */
#define portTICK_PERIOD_MS  1

/** 毫秒 → tick 转换 */
#define pdMS_TO_TICKS(ms)   ((ms) / portTICK_PERIOD_MS)

/** 获取系统 tick（从启动起的毫秒数） */
inline uint32_t xTaskGetTickCount(void)
{
    return (uint32_t)(clock() / (CLOCKS_PER_SEC / 1000));
}

#ifdef __cplusplus
}
#endif
