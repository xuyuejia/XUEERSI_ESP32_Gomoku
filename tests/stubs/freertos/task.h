/**
 * ================================================================
 * PC 测试 stub — 模拟 FreeRTOS task API
 * vTaskDelay → 平台 sleep
 * ================================================================
 */
#pragma once

#ifdef _WIN32
  #include <windows.h>
  #define TASK_DELAY_MS(ms) Sleep(ms)
#else
  #include <unistd.h>
  #define TASK_DELAY_MS(ms) usleep((ms) * 1000)
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** 模拟 vTaskDelay（tick 数 → 毫秒） */
inline void vTaskDelay(int ticks)
{
    TASK_DELAY_MS(ticks * portTICK_PERIOD_MS);
}

#ifdef __cplusplus
}
#endif
