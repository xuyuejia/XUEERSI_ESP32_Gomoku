# GitHub Release 发布模板

> 使用此模板发布新版本。将 `{VERSION}` 替换为实际版本号。

---

## 版本信息

- **版本号**：v{VERSION}
- **发布日期**：YYYY-MM-DD
- **硬件平台**：ESP32-WROVER-B + ST7735 160×128
- **固件文件名**：`gomoku-lvgl-v{VERSION}-esp32.bin`

---

## 更新日志

### 新增
- 

### 修复
- 

### 已知限制
- ST7735 屏幕右侧有 1px 残留竖线（`gap=0` 的已知副作用，不影响使用）
- 光标在棋盘边缘时可能部分遮挡（Canvas 边界裁剪）

---

## 固件下载

| 文件 | 说明 |
|------|------|
| [gomoku-lvgl-v{VERSION}-esp32.bin](./firmware/gomoku-lvgl-v{VERSION}-esp32.bin) | 完整固件（含 bootloader + 分区表 + 应用） |

### 烧录命令

```bash
# Linux / macOS
esptool.py --chip esp32 -p /dev/ttyUSB0 -b 460800 write_flash \
  0x1000 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/xrs_gomoku.bin

# Windows (PowerShell)
python -m esptool --chip esp32 -p COM14 -b 460800 write_flash `
  0x1000 build/bootloader/bootloader.bin `
  0x8000 build/partition_table/partition-table.bin `
  0x10000 build/xrs_gomoku.bin
```

> 或使用项目自带脚本：`python flash.py`

---

## 从源码编译

```bash
git clone https://github.com/{USER}/xrs_gomoku.git
cd xrs_gomoku
idf.py build
idf.py -p /dev/ttyUSB0 flash
```

详见 [README.md](./README.md)。

---

## 文件清单

```
xrs_gomoku/
├── main/               # 全部应用源码
├── components/lvgl/    # LVGL 9.2 图形库
├── pela_source/        # Pela AI 引擎原始参考
├── tests/              # PC 端单元测试
├── firmware/           # 预编译固件
├── CMakeLists.txt      # 构建入口
├── sdkconfig.defaults  # 默认 IDF 配置
├── PLAN.md             # 开发计划
├── DEVELOPMENT.md      # 开发复盘
├── README.md           # 项目说明
├── build.py            # 构建脚本
├── flash.py            # 烧录脚本
└── run_test.py         # 自动化测试
```

---

## 许可证

GNU General Public License v3.0 — 详见 [LICENSE](./LICENSE)。
