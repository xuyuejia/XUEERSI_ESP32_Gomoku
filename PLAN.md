# XRS Gomoku 开发计划（正式版）

> 最后更新：2026-06-27 | 版本：v4.0（完成） | 12 阶段 40 步 全部完成 ✅
> 硬件：ESP32-WROVER-B + ST7735 128×160 LCD | 框架：ESP-IDF v5.4 + LVGL v9.2 + Pela AI
> 原则：小步快跑、PC 自动化测试优先、中文注释、每阶段总结
> **📌 项目状态：全部 12 阶段完成。固件可烧录使用，文档已齐全。**

---

## 核心架构

```
main.c (C) — 入口 + 双核调度
├── ui.h/ui.cpp (C)          — 标题/棋盘Canvas/光标/状态栏/结果
├── input.h/input.cpp (C)    — 按键消抖/长按/游戏映射
├── audio.h/audio.cpp (C)    — LEDC PWM 蜂鸣器
├── ═══════ C/C++ 边界 ═══════
├── game.h/game.cpp (C++)    — 状态机/doMove/undo/胜负判定
├── ai_bridge.h/ai_bridge.cpp (C++) — AI流水线+难度分级
├── board.h/board.cpp (C++)  — Tsquare/17×17网格/board_export
├── evaluate.h/evaluate.cpp (C++)  — K[262144]模式表/evaluate/getEval
└── alfabeta.h/alfabeta.cpp (C++)  — alfabeta/try4/defend/databaseMove
```

## 关键接口契约（冻结）

```c
// board.h
Psquare Square(int x, int y);
void board_export(uint8_t out[15][15]);
void board_init(void);
void board_reset(void);

// evaluate.h
void evaluate_init(void);     // 生成K表 (1MB PSRAM, ~0.3s)
void evaluate(Psquare p);
int getEval(int player, Psquare p);

// game.h
typedef enum { DIFF_EASY=0, DIFF_MEDIUM=2, DIFF_HARD=4 } difficulty_t;
typedef enum { STATE_IDLE, STATE_PLAYER_TURN, STATE_AI_THINKING, STATE_WIN, STATE_LOSE, STATE_DRAW } game_state_t;
void game_init(difficulty_t diff);
int game_player_move(int x, int y);
int game_ai_move(int *x, int *y);
game_state_t game_get_state(void);
void game_restart(void);

// ai_bridge.h
int ai_find_best_move(difficulty_t diff, int *x, int *y);

// ui.h — 布局常量（已冻结）
#define BOARD_CELL_SIZE  7
#define BOARD_STONE_RADIUS 3
#define BOARD_GRID_PX    98
#define GRID_PAD         1
#define CANVAS_SIZE      100
#define STATUSBAR_HEIGHT 20
#define CANVAS_X         30
#define CANVAS_Y         24
#define SOUND_ICON_SZ    10
```

## 难度参数

| 难度 | 初始深度 | 最大深度 | 超时 | try4 | 随机因子 |
|------|---------|---------|------|------|---------|
| EASY | 2 | 4 | 500ms | 仅防守 | 30 |
| MEDIUM | 4 | 8 | 2000ms | 全启用 | 15 |
| HARD | 6 | 16 | 5000ms | 全启用 | 5 |

## PC 测试基础设施

```
tests/
  stubs/                     # mock ESP-IDF API
  build.bat                  # g++ -std=c++11 ...
  test_board.cpp             # 5 用例
  test_evaluate.cpp          # 8 用例
  test_alfabeta.cpp          # 8 用例
  test_game.cpp              # 6 用例
  test_ai_bridge.cpp         # 4 用例

main/test/
  test_board.c               # 10 用例（ESP32 硬件版，TEST_MODE=1 运行）
  test_evaluate.cpp          # 8 用例
  test_alfabeta.cpp          # 5 用例
  ...
```

### 自动化测试脚本 (`run_test.py`)

**防挂起特性**:
- 构建超时 300s → 超时自动 `taskkill` 清理
- 烧录前自动清理占用 COM 口的残留 python 进程
- 烧录超时 60s
- 串口监控限时 + 检测"测试完成"/"Guru Meditation"自动关闭
- 所有子进程均通过 `subprocess.run(timeout=...)` 保护

```bash
python run_test.py              # 一键测试（30s 监控）
python run_test.py --timeout 60 # 长测试
python run_test.py --monitor-only  # 仅监控
python run_test.py --skip-build    # 跳过构建
```

---

## 分步计划

### Phase 0 ✅ 已完成
骨架搭建：SPI+ST7735+LVGL+按键ISR+标题画面

---

### Phase 1: PC测试框架 + C/C++混合编译

**Step 1.0** — 修复构建脚本路径
- 修改 `build.py`、`flash.py`、`all.py`：`project_dir` 改为 `os.path.dirname(os.path.abspath(__file__))`
- 验证：`python build.py` 在项目目录下正常运行

**Step 1.1** — 创建 PC 测试 stub 头文件
- 新建 `tests/stubs/esp_timer.h`、`esp_log.h`、`esp_heap_caps.h`
- 新建 `tests/stubs/freertos/FreeRTOS.h`、`freertos/task.h`
- 新建 `tests/build.bat`：一键编译运行所有测试

**Step 1.2** — C/C++ 混合编译框架
- 修改 `main/CMakeLists.txt`：添加 C++ 源文件支持 (`SRCS "main.c" "board.cpp"`)
- 新建 `main/board.h`：`extern "C" int board_test_ping(void);`
- 新建 `main/board.cpp`：`extern "C" int board_test_ping(void) { return 42; }`
- `main.c` 中调用并打印结果

**Step 1.3** — C++ 编译验证
- 验证 `CONFIG_COMPILER_CXX_EXCEPTIONS=n`（默认，省flash）
- 验证 `CONFIG_COMPILER_CXX_RTTI=n`（默认，省flash）
- ESP32 编译通过 + 烧录 → 串口输出 `board_test_ping=42`

---

### Phase 2: 棋盘数据层

**Step 2.0** — PSRAM 验证
- 在 `board_init()` 前用 `malloc(1048576)` 分配 1MB 并写测试模式
- 串口打印 PSRAM 容量和读写验证结果

**Step 2.1** — Tsquare 结构体
- 填充 `main/board.h`：从 `pela_source/board.h` 迁移全部数据结构
- 含：`Tsquare`、`Tprior`、`PR2`、方向宏、评估常量 H10~H4
- 删除 `DWORD`→`uint32_t`，保留所有 C++ 模板函数

**Step 2.2** — board_init()
- 填充 `main/board.cpp`：实现 `init()` 移植版
- 分配 `(width+12)*(height+2)` = 459 个 Tsquare（SRAM）
- 设边界哨兵 z=3，空棋格 z=0、pv=4、ps[*]=1
- 计算 `diroff[0..8]`（基于 sizeof(Tsquare)）
- 实现 `Square(x,y)`

**Step 2.3** — board_export() + PC 测试
- 实现 `board_export(uint8_t out[15][15])`
- 新建 `tests/test_board.cpp`：5 个测试用例
- PC 编译运行，全部 PASS

**Step 2.4** — board_reset()
- 实现 `board_reset()`：遍历恢复初始状态
- 用于新游戏重新开始（避免 delete[]/new 内存碎片）

---

### Phase 3: 评估引擎

**Step 3.1** — evaluate 骨架
- 新建 `main/evaluate.h`：声明 K 表、gen()、init()、evaluate()、getEval()、findMax()
- 新建 `main/evaluate.cpp`：K 表用 `new PR2[262144]`（自动 PSRAM）

**Step 3.2** — gen() 模式表生成
- 从 `piskcomp.cpp` 迁移 `data[]` 数组和 `gen2()` 递归生成函数
- 硬编码 `info_exact5=0, info_caro=0, info_renju=0`（五子棋规则）
- 保留 `data[]` 双重用途：模式定义 + 开局库

**Step 3.3** — evaluate() 增量评估
- 迁移 `evaluate(Psquare p)`：4 方向 × 9 格窗口 → 查 K 表
- 迁移 `goodMoves[1..3]` 链表管理（高分格索引）
- 迁移 `getEval()` 和 `findMax()`

**Step 3.4** — PC 自动化测试
- 新建 `tests/test_evaluate.cpp`：8 个测试用例
- 覆盖：K表生成、空棋格 pv=4、活三/活四识别、goodMoves 链表

---

### Phase 4: AI 搜索引擎

**Step 4.1** — alfabeta 骨架
- 新建 `main/alfabeta.h/.cpp`
- 删除所有 Windows 依赖：`<windows.h>`→删除、`#pragma hdrstop`→删除
- 替换：`GetTickCount()`→`esp_timer_get_time()/1000`
- 替换：`Sleep()`→`vTaskDelay()`
- 迁移 `curMoves[1024]` 搜索栈

**Step 4.2** — alfabeta() 递归搜索
- 迁移核心 Alpha-Beta + 威胁计数器 strike
- 删除调试调用 `vis()`/`paintSquare()`/`print()`（`#ifdef DEBUG` 包裹）
- 超时检查：每 1000 节点查 `esp_timer_get_time()`

**Step 4.3** — try4() 强制攻防
- 迁移 `try4()`：无深度限制活四/冲四搜索
- 作为 `computer()` 的第一步调用

**Step 4.4** — getBestEval() 启发式选点
- 迁移 `getBestEval()`：带 lookAhead 的最优落子选择
- 含随机因子（难度控制用）

**Step 4.5** — computer1() 单深度搜索
- 迁移 `computer1()`：attack → test → defend 三阶段
- 设置 `terminateAI` 标志控制搜索终止

**Step 4.6** — databaseMove() 开局库
- 从 `piskcomp.cpp:616` 迁移
- 8 种对称变换 + `data[]` 查表

**Step 4.7** — defend() 防守搜索
- 从 `alfabeta.cpp:444` 迁移
- 候选防守点排序 + 模拟攻防

**Step 4.8** — PC 完整搜索测试
- 新建 `tests/test_alfabeta.cpp`：8 个测试用例
- 覆盖：空棋盘首步、活三防守、活四必胜、超时兜底、栈深度

---

### Phase 5: 游戏逻辑

**Step 5.1** — game 模块
- 新建 `main/game.h/.cpp`
- 定义 `difficulty_t`、`game_state_t` 枚举
- 实现棋谱栈（`move_t` 含 Psquare + player，最大 225）

**Step 5.2** — doMove/undo/checkWin
- `game_do_move(x,y,player)`：Square→设z→evaluate→入栈
- `game_undo()`：弹栈→清z→evaluate回退（连调两次撤AI+玩家步）
- `game_check_win()`：`h[player].pv >= H4`

**Step 5.3** — PC 测试
- 新建 `tests/test_game.cpp`：6 个测试用例
- 完整对弈、undo 正确性、满盘平局、边界落子

---

### Phase 6: AI 桥接 + 难度分级 ✅

**Step 6.1** — ai_bridge 接口 ✅
- 新建 `main/ai_bridge.h/.cpp` ✅
- 实现 `ai_find_best_move(difficulty_t diff, int *x, int *y)` ✅
- 封装完整 `computer()` 流水线 ✅
- 难度参数映射表（深度/超时/try4/随机因子）✅

**Step 6.2** — 硬件测试 ✅
- 新建 `main/test/test_ai_bridge.cpp`：6 组 21 项测试全部通过 ✅
- EASY/MEDIUM/HARD 落子有效、不超时 ✅
- 连续 5 步搜索稳定 ✅
- 难度参数预设验证 ✅

---

### Phase 7: 双核通信框架 ✅

**Step 7.1** — 通信协议 ✅
- `main/ipc.h`: ai_request_t / ai_response_t / ai_cmd_t ✅
- FreeRTOS 队列：`ai_queue`(容量4) / `ai_result_queue`(容量2) ✅

**Step 7.2** — AI 搜索任务 ✅
- `main/ipc.cpp`: ai_task_fn() 绑定 Core 0, 优先级 8, 栈 12KB ✅
- `ipc_ai_find_move()` 同步请求-响应接口（可设超时）✅
- `ipc_init()` / `ipc_deinit()` 生命周期管理 ✅
- 14/14 硬件测试通过 ✅

---

### Phase 8: UI — 棋盘渲染 ✅

**Step 8.1** — Canvas 初始化 ✅
- `main/ui.h/.cpp` ✅
- `lv_canvas` 100×100（24KB SRAM buf），位于 (30,24) 居中 ✅
- 15×15 网格（格子间距 7px，网格总宽 98px）+ 9 星位标记点 ✅
- 深海军蓝主题（#002A58），木色棋盘底（#B8A080）✅

**Step 8.2** — 棋子 + 光标 ✅
- `ui_draw_stone()` 黑白实心圆（r=3px）✅
- `ui_move_cursor()` 红色闪烁矩形光标 5×5（500ms 周期）✅

**Step 8.3** — 多屏架构 ✅
- LVGL 原生多屏：`lv_obj_create(NULL)` + `lv_screen_load()` 切换 ✅
- 状态栏 `lv_layer_top()` 共享层（高 20px）✅

**Step 8.4** — 状态栏 ✅
- 顶部 20px 深色条 + 格式化文字接口 + 喇叭图标 ✅

**Step 8.5** — 标题/结果画面 ✅
- 标题画面（GOMOKU / Human vs AI / Press A）✅
- 结果画面（胜/负/平 + 重开提示）✅

**⚠️ 踩坑记录**
- ST7735 与 LVGL 双重旋转导致对角撕裂 → 仅用 LVGL 软件旋转（swap_xy+mirror_x），ST7735 端不做任何旋转
- `lv_display_set_gap()` 非零值导致斜纹撕裂 → 永久设为 0
- 坐标标签（行号/列号）因 7px 格距+14px 字体无法容纳 → 取消

---

### Phase 9: 输入处理 + 音效 ✅

**Step 9.1** — 按键封装 ✅
- `main/input.h/.cpp` ✅
- 6 键 GPIO ISR（下降沿触发，150ms 防抖）✅
- B 键长按 > 500ms 检测 ✅
- 事件轮询接口 `input_poll()` / `input_wait()` ✅

**Step 9.2** — 游戏输入映射 ✅
- 方向→光标、A→落子、B短→切音效、B长→回标题 ✅

**Step 9.3** — 蜂鸣器音效 ✅
- `main/audio.h/.cpp` ✅
- GPIO14, LEDC PWM, 6 种音效（落子/AI/胜/负/平/菜单）✅
- 全局 `g_audio_enabled` 开关，`audio_set_enabled()` 即时生效 ✅

---

### Phase 10: 设置画面 ✅

**Step 10.1** — 设置菜单 UI ✅
- 三行选项：Level(1-5) / First(Player/AI) / Sound(On/Off) ✅
- 第 4 行 START 按钮启动对局 ✅
- 双视觉态：焦点行反色高亮 + 非焦点行下划线标记当前值 ✅
- 行距 21px，14px 字体，160×128 屏上舒适可读 ✅

**Step 10.2** — 音效开关 UI 联动 ✅
- 10×10 RGB565 位图图标（`lv_image` 控件）✅
- 开启态：白色喇叭轮廓 | 关闭态：灰色喇叭+红色斜叉 ✅
- 状态栏子对象，靠右垂直居中，间距 4px ✅

**⚠️ 踩坑记录**
- 喇叭图标第一版：纯色 `lv_obj` 矩形 → 无轮廓，无法辨识
- 第二版：`lv_layer_top()` 同层渲染被状态栏遮挡（仅显示 1/4）→ 改为 `statusbar_obj` 子对象
- 第三版：RGB565 位图数组 + `lv_image` 控件，1:1 像素显示 → 正常
- RGB565 色值需显式 `(uint16_t)` 转换，避免 -Wnarrowing 编译错误

---

### Phase 11: 全流程集成 ✅

**Step 11.1** — 完整游戏循环 ✅
- 标题→设置→玩家落子→AI思考→交替→胜负→结果→重开 ✅
- 方向键移光标、A 落子、B 短按切音效、B 长按回标题（自动复位音效开）✅
- 音效反馈（落子/AI/胜/负/菜单/平局）✅

**Step 11.2** — 音效状态管理 ✅
- `ui_show_title()` 内置音效复位（`g_sound_on=true` + 图标更新 + 硬件）✅
- 所有回到标题的路径统一复位 ✅

**⚠️ 踩坑记录**
- `g_sound_on` 与 `g_audio_enabled` 分离导致静音不即时 → `ui_settings_change_val()` 增加 `audio_set_enabled()` 调用
- `game_check_win` 原用 `h[].pv >= H4`（冲四）误判胜利 → 重写为方向连续计数法
- K 表 `evaluate_init()` 未在正常模式调用 → 移到 `app_main` 启动阶段
- 音效复位遗漏：仅 B 长按路径重置、B 按返回和结果页 B 未重置 → 统一到 `ui_show_title()` 内处理

---

### Phase 12: 收尾归档 ✅

> 核心功能开发完成，文档与发布准备就绪。

**Step 12.1** — 全量代码中文注释 ✅
- `main.c`、`audio.cpp`、`input.cpp`、`game.cpp`、`ui.cpp`、`ui.h` 等全部应用源文件已添加中文注释
- 文件头（硬件平台/依赖/日期）+ 函数注释（功能/入参/返回值）+ 变量注释 + 分段逻辑注释

**Step 12.2** — 开发问题复盘与经验总结 ✅
- `DEVELOPMENT.md`：18 个问题（驱动4+UI6+逻辑5+编译3），含现象→根因→方案→避坑
- 4 大核心注意事项（ST7735 适配/LVGL 低分辨率布局/按键导航/全局状态同步）
- 调试方法论 + 常见故障快速定位表

**Step 12.3** — 项目完整说明文档 ✅
- `README.md`：项目简介、硬件环境、软件架构、功能清单、操作说明、目录结构、编译烧录、移植指南

**Step 12.4** — GitHub 发布打包 ✅
- `RELEASE.md`：版本发布模板（更新日志 + 固件下载 + 烧录命令）
- `firmware/README.md`：固件命名规则与烧录说明
- `.gitignore`：已排除 build/、sdkconfig、__pycache__ 等

**Step 12.5** — 性能调优（可后续按需进行）
- AI 搜索参数微调、Canvas 帧率确认
- 屏幕切换内存泄漏修复、光标定时器泄漏修复

---

## 开发问题总结

### 🔴 硬件/驱动层
| # | 问题 | 现象 | 根因 | 解决 |
|---|------|------|------|------|
| 1 | ST7735 双旋转撕裂 | 画面斜纹错位 | LVGL 和 ST7735 同时做旋转 | 仅 LVGL 软件旋转，ST7735 不做 |
| 2 | `set_gap()` 撕裂 | 非零 gap 斜纹 | ST7735 驱动与 LVGL gap 不兼容 | 永久 `gap=0` |

### 🟡 UI 层
| # | 问题 | 现象 | 根因 | 解决 |
|---|------|------|------|------|
| 3 | 喇叭图标遮挡 | 只显示 1/4 | `lv_layer_top()` 同层渲染顺序 | 改为 `statusbar_obj` 子对象 |
| 4 | 喇叭图标无轮廓 | 纯色方块，不辨功能 | 误用 `lv_obj` 矩形替代图片控件 | `lv_image` + RGB565 位图 |
| 5 | RGB565 编译错误 | `-Wnarrowing` | `0x8C8C8C` 超出 `uint16_t` | 显式 `(uint16_t)` 转换 + 精确 RGB565 值 |
| 6 | 坐标标签无法容纳 | 14px 字在 7px 格距放不下 | 物理尺寸冲突 | 取消行列标签 |
| 7 | 设置页布局难调 | 多次迭代 | 160×128 空间紧张 | 绝对定位 + 21px 行距 + 双视觉态 |

### 🟠 游戏逻辑层
| # | 问题 | 现象 | 根因 | 解决 |
|---|------|------|------|------|
| 8 | 胜利判定错误 | 冲四即判胜 | `h[].pv >= H4`（含冲四） | 方向连续计数法（真正五连） |
| 9 | K 表未初始化 | AI 不工作 | `evaluate_init()` 未调用 | 移入 `app_main` 启动阶段 |
| 10 | 音效静音不即时 | B 短按无效 | `g_sound_on` 和 `g_audio_enabled` 分离 | 设置变更时同步调 `audio_set_enabled()` |
| 11 | 音效复位不完整 | 回标题仍静音 | 多条路径未复位 | 统一到 `ui_show_title()` 内处理 |

### 🟢 编译/链接
| # | 问题 | 现象 | 根因 | 解决 |
|---|------|------|------|------|
| 12 | `sound_icon` 重定义 | 编译错误 | `static` 变量在两处声明 | 删除重复声明 |
| 13 | `ui_settings_get_selected_row` 隐式声明 | main.c 编译失败 | 函数未在头文件声明 | 添加到 `ui.h` |

---

## 监控指标

| 指标 | 预警线 | 监控方式 |
|------|--------|---------|
| AI 搜索栈余量 | < 1KB | `uxTaskGetStackHighWaterMark` |
| SRAM 空闲 | < 50KB | `heap_caps_get_free_size(MALLOC_CAP_INTERNAL)` |
| PSRAM 空闲 | < 2MB | `heap_caps_get_free_size(MALLOC_CAP_SPIRAM)` |
| K 表生成耗时 | > 10s | `esp_timer_get_time` |
| 每局内存泄漏 | > 1KB | 对弈前后 heap 差值 |

## 技术要点

- **PSRAM 分配**：`CONFIG_SPIRAM_USE_MALLOC=y`，`new PR2[262144]` 自动走 PSRAM
- **C++ 标准**：ESP-IDF v5.4 默认 C++23 + GNU 扩展
- **diroff**：运行时基于 sizeof(Tsquare) 计算，PC/ESP32 自动适配
- **空棋格初始值**：pv=4, ps[*]=1（不是 0！）
- **data[] 双重用途**：模式定义 + 开局库（8 对称变换）
- **computer() 流水线**：firstMove→try4(0)→try4(1)→getBestEval→迭代加深(computer1: attack→test→defend)
- **Stub 方案**：`tests/stubs/` 目录 + `-I` 优先搜索，源文件零修改
- **PC g++ 安装**：`winget install BrechtSanders.WinLibs.POSIX.UCRT`（便携 MinGW-w64）
- **ESP32 测试**：`TEST_MODE=1` 编译固件，烧录后串口输出测试结果
