# 固件发布目录

存放预编译的 .bin 固件文件。

## 命名规则

```
gomoku-lvgl-v{MAJOR}.{MINOR}.{PATCH}-{HARDWARE}.bin

示例:
  gomoku-lvgl-v1.0.0-esp32.bin      # ESP32-WROVER-B 版本
```

## 烧录说明

固件包含 bootloader + 分区表 + 应用，烧录地址:

| 分区 | 偏移 | 文件 |
|------|------|------|
| bootloader | 0x1000 | bootloader.bin |
| partition table | 0x8000 | partition-table.bin |
| app | 0x10000 | xrs_gomoku.bin |

详见项目根目录 README.md 中的烧录指南。
