# Pela 引擎原始源码参考

> 来源: https://github.com/plastovicka/Piskvork  
> 许可: GPLv3  
> 作者: Petr Laštovička
>
> 此目录保存 Pela 引擎的**原始源代码**，作为移植参考。
> **不要直接修改这些文件**——移植工作在 `main/` 目录进行。

## 文件说明

| 原始文件 | 移植目标 | 说明 |
|---------|---------|------|
| `board.h` | `main/board.h` | Tsquare 结构体、方向宏、评估常量 H10~H4 |
| `piskcomp.cpp` | `main/board.cpp` + `main/evaluate.cpp` | 棋盘初始化 init()、模式表 gen()、评估 evaluate()、getEval()、getBestEval() |
| `alfabeta.cpp` | `main/alfabeta.cpp` | Alpha-Beta 搜索 alfabeta()、威胁搜索 try4()、防守 defend() |
| `pisktur.cpp` | `main/ai_bridge.cpp` | 桥接接口 computer()、doMove()、brain_turn() |
| `pisqpipe.h` / `pisqpipe.cpp` | **删除**（Piskvork 协议通信层，ESP32 不需要） |
| `README.txt` | 参考 | 算法说明 |

## 移植要点

1. 删除 `#include <windows.h>`、`#pragma hdrstop`
2. `GetTickCount()` → `xTaskGetTickCount() * portTICK_PERIOD_MS`
3. `Sleep()` → `vTaskDelay(pdMS_TO_TICKS(...))`
4. 调试函数 `print()`/`paintSquare()`/`vis()` → 删除或替换为 ESP_LOGI
5. `brain_*()` Piskvork 协议函数 → 删除，用 ai_find_best_move() 替代
6. 模式表 `K[262144]` → 放入 PSRAM（2MB）
7. `computer()` 主循环 → 改造成 FreeRTOS 任务，Core 0 独立运行

## 算法概述（来自 README.txt）

> evaluate() 为所有棋盘格子计算评估值，存入 h[0] 和 h[1]（两玩家分数）。
> 评估沿 4 方向计算，存入 ps[0..3]，求和后存入 pv。
> 启动时创建 K[262144] 数组，包含所有 9 格排列的评估值。
> 高分格子放入链表 goodMoves[1..3]。
> 搜索先找活四（try4，无深度限制），再通过 alfabeta 进行深度搜索。
> 搜索深度从 6 开始，迭代加深直至超时。
> 攻防搜索独立进行，有一定随机性避免棋局重复。
