# GitHub Release — v1.0.0

> 首发版本：完整五子棋人机对弈，Pela AI + LVGL 9.2 图形界面。

---

## 版本信息

- **版本号**：v1.0.0
- **发布日期**：2026-06-27
- **硬件平台**：ESP32-WROVER-B + ST7735 160×128
- **固件文件名**：`gomoku-lvgl-v1.0.0-esp32.bin`

---

## 更新日志

### 首次发布
- 🧠 Pela Alpha-Beta AI 引擎，5 级难度（搜索深度 2~16，超时 0.5~5s）
- 🎨 LVGL 9.2 多屏图形界面（标题/设置/游戏/结果）
- 🔊 LEDC PWM 蜂鸣器音效（落子/AI/胜/负/平/菜单）
- 🎮 6 键实体按键操控（↑↓←→ A B），B 键短按/长按双功能
- 📐 100×100 Canvas 棋盘，15×15 网格，5×5 红色闪烁光标
- 🔔 10×10 RGB565 位图喇叭图标（白色开/灰色关+斜叉）
- 🖥️ ST7735 横屏适配（LVGL 软件旋转，硬件不做旋转）
- 📝 完整中文注释 + 开发文档 + 问题复盘

### 已知限制
- ST7735 右侧 1px 残留竖线（gap=0 已知副作用，不影响使用）
- 光标在棋盘边缘时可能部分裁剪
- AI 最高难度（Level 5）搜索可达 5 秒

---

## 固件下载

| 文件 | 说明 | 大小 |
|------|------|------|
| [gomoku-lvgl-v1.0.0-esp32.bin](./firmware/gomoku-lvgl-v1.0.0-esp32.bin) | 应用固件 | 528KB |
| [bootloader.bin](./firmware/bootloader.bin) | Bootloader | 25KB |
| [partition-table.bin](./firmware/partition-table.bin) | 分区表 | 3KB |

### 烧录命令

```bash
# ESP32 (替换 COM 端口)
python -m esptool --chip esp32 -p COM14 -b 460800 write_flash \
  0x1000 firmware/bootloader.bin \
  0x8000 firmware/partition-table.bin \
  0x10000 firmware/gomoku-lvgl-v1.0.0-esp32.bin
```

---

## 从源码编译

```bash
git clone https://github.com/xuyuejia/XUEERSI_ESP32_Gomoku.git
cd XUEERSI_ESP32_Gomoku
idf.py build
idf.py -p /dev/ttyUSB0 flash
```

详见 [README.md](./README.md)。
