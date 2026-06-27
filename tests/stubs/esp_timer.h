/**
 * ================================================================
 * PC 测试 stub — 模拟 esp_timer_get_time()
 * 在 PC 上用 clock() 替代 ESP32 的高精度定时器
 * ================================================================
 */
#pragma once

#include <time.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 返回微秒级时间戳（模拟 esp_timer_get_time） */
inline uint64_t esp_timer_get_time(void)
{
    return (uint64_t)clock() * 1000000 / CLOCKS_PER_SEC;
}

#ifdef __cplusplus
}
#endif
