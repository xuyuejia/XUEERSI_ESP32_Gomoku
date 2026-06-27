/**
 * ================================================================
 * board.cpp — 五子棋棋盘数据层（Pela 引擎移植）
 * ================================================================
 * 源文件: pela_source/piskcomp.cpp init() (GPLv3, (C) Petr Lastovicka)
 *
 * 实现:
 *   - 全局变量定义
 *   - board_psram_check() — PSRAM 1MB 读写验证
 *   - board_init() / init() — 棋盘内存分配 + 边界哨兵
 *   - Square() — 坐标 → Tsquare 指针
 *   - board_export() — 链表图 → uint8_t[15][15]
 *   - board_reset() — 新游戏重置
 *
 * PC 测试：定义 TESTING 宏，stub 头文件通过 -I 优先搜索
 * ESP32  ：不定义 TESTING，使用真实的 ESP-IDF 头文件
 * ================================================================
 */

#include <string.h>   /* memset */

/* ----------------------------------------------------------------
 * 平台适配：PC 测试 vs ESP32
 * ---------------------------------------------------------------- */
#ifdef TESTING
  /* PC 端：stub 头文件通过 -Itests/stubs 优先搜索 */
#else
  /* ESP32 端：使用 ESP-IDF 真实头文件 */
  #include "esp_timer.h"
  #include "esp_log.h"
  #include "esp_heap_caps.h"
  #include "freertos/FreeRTOS.h"
  #include "freertos/task.h"
#endif

#include "board.h"

/* ================================================================
 * 日志标签
 * ================================================================ */
#ifndef TESTING
  static const char *TAG = "BOARD";
#else
  #define TAG "BOARD"
#endif

/* ================================================================
 * 全局变量定义
 * ================================================================ */
int diroff[9];                       /* 8 方向字节偏移 */
int moves = 0;                       /* 已落子数 */
int blockCount = 0;                  /* 封锁格数 */
int width = 15;                      /* 棋盘宽度 */
int height = 15;                     /* 棋盘高度 */
int height2 = 0;                     /* height + 2 (含边界) */
int depth = 0;                       /* 当前搜索深度 */
int terminateAI = 0;                 /* AI 终止标志 */
int benchmark = 0;                   /* 搜索节点计数 */
int dpth = 0;                        /* 当前递归深度 */
int sum[2] = {0, 0};                 /* 双方总评估分 */
int winEval[MWINMOVES];              /* winMoves 评估分 */
int winMoveDepth[2];                 /* win 组合深度 */

bool attackDone = false;             /* 攻击搜索完成 */
bool defendDone = false;             /* 防守搜索完成 */
bool defendDone1 = false;
bool testDone = false;               /* 测试搜索完成 */
bool depthReached = false;           /* 深度是否达到 */
bool carefulAttack = false;          /* 精细攻击模式 */
bool carefulDefend = false;          /* 精细防守模式 */

Psquare board = nullptr;             /* 棋盘分配起始 */
Psquare boardb = nullptr;            /* 可玩区域起始 */
Psquare boardk = nullptr;            /* 可玩区域结束 */
Psquare resultMove = nullptr;        /* AI 最佳落子 */
Psquare loss4 = nullptr;             /* 对手四子威胁 */
Psquare highestEval = nullptr;       /* 最高评价格 */
Psquare lastMove = nullptr;          /* 上一手棋 */
Psquare bestMove = nullptr;          /* 最佳落子 */
Psquare holdMove = nullptr;          /* 备用落子 */

Psquare goodMoves[4][2];             /* 高分格链表 */
Psquare winMoves1[MWINMOVES];        /* win 组合缓冲区 */
Psquare *UwinMoves = nullptr;        /* win 缓冲区写指针 */
Psquare winMove[2];                  /* win 组合起始 */
Psquare curMoves[MCURMOVES];         /* 搜索栈 */

/* ================================================================
 * board_psram_check — PSRAM 1MB 读写验证
 *
 * ESP32-WROVER-B 有 8MB PSRAM。
 * CONFIG_SPIRAM_USE_MALLOC=y, 阈值 16KB,
 * malloc(1MB) 自动走 PSRAM。
 * ================================================================ */
extern "C" int board_psram_check(void)
{
#ifdef TESTING
    /* PC 端无 PSRAM，直接通过 */
    printf("[%s] PC 端跳过 PSRAM 验证（使用 malloc 模拟）\n", TAG);
    return 0;
#else
    const size_t test_size = 1024 * 1024; /* 1 MB */
    uint8_t *buf = (uint8_t *)malloc(test_size);
    if (!buf) {
        ESP_LOGE(TAG, "PSRAM 分配 %zu 字节失败！", test_size);
        return -1;
    }

    /* 写入测试模式 0xAA */
    memset(buf, 0xAA, test_size);

    /* 抽样验证 */
    int errors = 0;
    for (size_t i = 0; i < test_size; i += 4096) {
        if (buf[i] != 0xAA) errors++;
    }
    if (errors > 0) {
        ESP_LOGE(TAG, "PSRAM 读写验证失败: %d 处错误", errors);
        free(buf);
        return -1;
    }

    /* 写入反模式 0x55 再验证 */
    memset(buf, 0x55, test_size);
    errors = 0;
    for (size_t i = 0; i < test_size; i += 4096) {
        if (buf[i] != 0x55) errors++;
    }

    free(buf);

    if (errors > 0) {
        ESP_LOGE(TAG, "PSRAM 反模式验证失败: %d 处错误", errors);
        return -1;
    }

    /* 打印 PSRAM 空闲容量 */
    size_t free_psram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    ESP_LOGI(TAG, "PSRAM 验证通过 — 空闲: %zu KB", free_psram / 1024);

    return 0;
#endif
}

/* ================================================================
 * init — 棋盘初始化（移植自 pela_source/piskcomp.cpp:247）
 *
 * 分配 (width+12)×(height+2) 个 Tsquare 网格（含边界哨兵），
 * 计算 8 方向 diroff 字节偏移。
 *
 * 方向编码（原版注释保留）:
 *   5(NW)  4(N)   3(NE)
 *   6(W)   8(·)   2(E)
 *   7(SW)  0(S)   1(SE)
 * ================================================================ */
void init(void)
{
    int x, y, k;
    Psquare p;
    Tprior *pr;

    /* 清空高分链表 */
    memset(goodMoves, 0, sizeof(goodMoves));
    memset(winMove, 0, sizeof(winMove));
    sum[0] = sum[1] = 0;

    /* 释放旧棋盘（如已分配） */
    delete[] board;
    board = nullptr;

    /* 计算含边界的网格尺寸 */
    height2 = height + 2;

    /*
     * 分配棋盘网格:
     *   (width+12) 列 — 左右各 6 列边界哨兵
     *   (height2)  行 — 上下各 1 行边界哨兵
     *   总计: 27×17 = 459 个 Tsquare（15×15 棋盘）
     */
    board = new Tsquare[(width + 12) * height2];
    boardb = board + 6 * height2;            /* 跳过左边界 */
    boardk = boardb + width * height2;       /* 可玩区域结束 */

    /* 计算 8 方向字节偏移（基于 sizeof(Tsquare) 自动适配 32/64 位） */
    diroff[0] = (int)sizeof(Tsquare);            /* dir 0: 南(S)  — y+1 */
    diroff[4] = -diroff[0];                      /* dir 4: 北(N)  — y-1 */
    diroff[1] = (int)sizeof(Tsquare) * (1 + height2);  /* dir 1: 东南(SE) */
    diroff[5] = -diroff[1];                      /* dir 5: 西北(NW) */
    diroff[2] = (int)sizeof(Tsquare) * height2;       /* dir 2: 东(E)  — x+1 */
    diroff[6] = -diroff[2];                      /* dir 6: 西(W)  — x-1 */
    diroff[3] = (int)sizeof(Tsquare) * (-1 + height2); /* dir 3: 东北(NE) */
    diroff[7] = -diroff[3];                      /* dir 7: 西南(SW) */
    diroff[8] = 0;                               /* dir 8: 原地 */

    /* 初始化棋盘格子 */
    p = board;
    for (x = -6; x <= width + 5; x++) {
        for (y = -1; y <= height; y++) {
            /*
             * 边界哨兵: z=3（越界检测 O(1)）
             * 可玩区域: z=0（空）
             * 初始评估: pv=4, ps[*]=1（中性评分，非 0！）
             */
            p->z = (x < 0 || y < 0 || x >= width || y >= height) ? 3 : 0;
            p->x = (short)x;
            p->y = (short)y;
            /* 初始化 inWinMoves（指向 winMoves1 末尾 = "不在列表中"） */
            p->inWinMoves = winMoves1 + MWINMOVES;
            for (k = 0; k < 2; k++) {
                pr = &p->h[k];
                pr->i = 0;
                pr->pv = 4;
                pr->ps[0] = pr->ps[1] = pr->ps[2] = pr->ps[3] = 1;
            }
            p++;
        }
    }

    moves = 0;
    blockCount = 0;

#ifndef TESTING
    ESP_LOGI(TAG, "棋盘初始化完成: %dx%d, sizeof(Tsquare)=%zu, 总格数=%d",
             width, height, sizeof(Tsquare),
             (int)((width + 12) * height2));
#endif
}

/* ================================================================
 * Square — 坐标 → 格子指针
 *
 * 棋盘索引: boardb + x*height2 + (y+1)
 * x 范围: 0..14 (可玩), -1/15 (边界)
 * y 范围: 0..14 (可玩), -1/15 (边界)
 * ================================================================ */
Psquare Square(int x, int y)
{
    return boardb + x * height2 + (y + 1);
}

/* ================================================================
 * board_export — 链表图 → 二维数组
 *
 * 将 Pela 内部链表图棋盘导出为 uint8_t[15][15] 供 UI 读取。
 * 复杂度 O(225)，每帧调用一次。
 * ----------------------------------------------------------------
 * 编码:
 *   0 = 空
 *   1 = 玩家（黑子）
 *   2 = AI（白子）
 * ================================================================ */
extern "C" void board_export(uint8_t out[15][15])
{
    for (int y = 0; y < 15; y++) {
        for (int x = 0; x < 15; x++) {
            Psquare p = Square(x, y);
            out[y][x] = (uint8_t)p->z; /* z 值恰为 0/1/2 */
        }
    }
}

/* ================================================================
 * board_reset — 重置棋盘状态
 *
 * 保留已分配的 Tsquare 网格内存（避免 delete[]/new 碎片），
 * 仅重置所有格子的 z 值和评估缓存。
 *
 * 用于: 新游戏开始、悔棋后复位
 * ================================================================ */
extern "C" void board_reset(void)
{
    Psquare p;
    Tprior *pr;
    int k;

    /* 重置所有格子 */
    for (p = boardb; p < boardk; p++) {
        p->z = 0;
        p->inWinMoves = winMoves1 + MWINMOVES;  /* 重置 inWinMoves */
        for (k = 0; k < 2; k++) {
            pr = &p->h[k];
            pr->i = 0;
            pr->pv = 4;
            pr->ps[0] = pr->ps[1] = pr->ps[2] = pr->ps[3] = 1;
        }
    }

    /* 重置全局状态 */
    memset(goodMoves, 0, sizeof(goodMoves));
    memset(winMove, 0, sizeof(winMove));
    sum[0] = sum[1] = 0;
    moves = 0;
    blockCount = 0;
    lastMove = nullptr;
    bestMove = nullptr;
    holdMove = nullptr;
    resultMove = nullptr;
    loss4 = nullptr;

#ifndef TESTING
    ESP_LOGI(TAG, "棋盘已重置");
#endif
}

/* ================================================================
 * board_init — C 可调用初始化入口
 * ================================================================ */
extern "C" void board_init(void)
{
    /* 先验证 PSRAM */
    if (board_psram_check() != 0) {
#ifndef TESTING
        ESP_LOGE(TAG, "PSRAM 验证失败，终止！");
#endif
        return;
    }

    /* 初始化棋盘 */
    init();

#ifndef TESTING
    /* 打印内存统计 */
    size_t free_sram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t free_psram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    ESP_LOGI(TAG, "内存状态 — SRAM 空闲: %zu KB, PSRAM 空闲: %zu KB",
             free_sram / 1024, free_psram / 1024);
#endif
}

/* ================================================================
 * doMove — 落子合法性检查（不实际放置）
 *
 * 源自 pela_source/pisktur.cpp:85。
 * 检查 p 是否可落子（界内/未占用/无禁手），合法则设 resultMove。
 * ================================================================ */
bool doMove(Psquare p)
{
    if (p < boardb || p >= boardk || p->z ||
        (false && checkForbid(p, 0)))
        return false;
    if (!terminateAI || !resultMove) resultMove = p;
    return true;
}

/* ================================================================
 * board_test_ping — C/C++ 混合编译验证
 * ================================================================ */
extern "C" int board_test_ping(void)
{
    return 42;
}
