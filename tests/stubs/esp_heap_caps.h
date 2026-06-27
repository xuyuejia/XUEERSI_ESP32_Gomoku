/**
 * ================================================================
 * PC 测试 stub — 模拟 heap_caps_malloc / heap_caps_free
 * 在 PC 上直接用 malloc / free 替代
 * ================================================================
 */
#pragma once

#include <stdlib.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 模拟 ESP32 的 MALLOC_CAP_SPIRAM 标志位 */
#define MALLOC_CAP_SPIRAM   4
#define MALLOC_CAP_INTERNAL 2
#define MALLOC_CAP_DMA      8

/** PC 上直接走 malloc，忽略 caps 参数 */
inline void *heap_caps_malloc(size_t size, uint32_t caps)
{
    (void)caps;
    return malloc(size);
}

inline void heap_caps_free(void *ptr)
{
    free(ptr);
}

inline size_t heap_caps_get_free_size(uint32_t caps)
{
    (void)caps;
    return 1024 * 1024 * 8; /* PC 上返回 8MB 模拟 */
}

#ifdef __cplusplus
}
#endif
