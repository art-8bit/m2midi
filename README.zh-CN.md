# M2MIDI — 适用于 M5Stack Cardputer ADV 的 BLE MIDI 键盘

[Русский](README.md) | [English](README.en.md) | **中文**

本固件可将 **M5Stack Cardputer ADV (ESP32-S3)** 变成 BLE MIDI 控制器。设备可以通过 Bluetooth LE 作为 MIDI 键盘连接（例如连接到支持 BLE MIDI 的 DAW 或主机），并使用 Cardputer ADV 内置键盘或外接矩阵键盘进行演奏。

> **目标设备：Cardputer ADV。** 普通 Cardputer（v1.1）未经测试，不保证兼容。

项目基于 Arduino/PlatformIO 开发，使用 [tttapa/Control Surface](https://github.com/tttapa/Control-Surface) 库实现 BLE MIDI。

## 功能特性

- 通过 `Control Surface` 实现 **BLE MIDI**（Bluetooth Low Energy MIDI）。
- **两种音符输入源**：
  - Cardputer ADV 内置键盘；
  - 外接矩阵键盘（通过 74HC595 + 74HC165 移位寄存器扫描）。
- 输入源模式：仅内置 / 仅矩阵 / 两者同时。
- 屏幕菜单可设置：
  - 八度（`-2 ... +2`）；
  - 力度 velocity（`0 ... 127`）；
  - BLE 发射功率（`-12 .. +9 dBm`，`N/A`）；
  - MIDI 通道（`1 ... 16`）；
  - 键盘输入源；
  - 矩阵键盘启用/禁用。
- 240x135 **横屏**显示，使用双缓冲（`M5Canvas`）。
- 显示当前音符、velocity、MIDI 音符编号、BLE 状态和电池电量。
- 从演奏模式返回菜单时发送 `All Notes Off`（CC 123）。

## 硬件

- **开发板：** M5Stack Cardputer ADV (ESP32-S3)。
- **屏幕：** 内置 240x135，横屏。
- **内置键盘：** 用于演奏和菜单操作。
- **外接矩阵（可选）：** 最多 4 行 × 10 列。

### 矩阵键盘引脚

| 信号 | GPIO | 用途 |
|---|---:|---|
| `SR_DATA_OUT` | G3 | DS（74HC595 数据输入） |
| `SR_CLOCK` | G4 | SH/CP（共享时钟） |
| `SR_LATCH_OUT` | G5 | ST/Latch（74HC595 锁存） |
| `SR_LOAD_IN` | G6 | PL（74HC165 并行加载） |
| `SR_DATA_IN` | G13 | Q7（74HC165 数据输出） |

引脚可在 [`src/config.h`](src/config.h) 中配置。

### 矩阵映射

默认情况下，[`src/config.h`](src/config.h) 定义了 4×10 映射（数值表示相对于当前八度 `C` 的半音偏移；`-1` = 未使用）：

- 第 0 行（白键）：`C D E F G A B C D E`
- 第 1 行（黑键）：`C# D# - F# G# A# - C# D# -`
- 第 2–3 行：预留（`0`，可重新分配）。

## 操作说明

### 菜单

| 按键 | 动作 |
|---|---|
| `;` (I) | 向上移动 |
| `.` (K) | 向下移动 |
| `,` (J) | 减小数值 |
| `/` (L) | 增大数值 |
| `Enter` | 进入演奏模式（`Play Mode` 项） |

### 演奏模式（Play Mode）

| 按键/动作 | 结果 |
|---|---|
| `A S D F G H J K L ;` | 白键音符（`C ... E`） |
| `W E T Y U O P` | 黑键音符（`C# ... D#`） |
| 矩阵键盘 | 按 `MATRIX_MAP` 发送对应音符 |
| `Backspace` | 返回菜单 + All Notes Off |

当前八度设置对两种键盘同时生效。

## BLE MIDI

- BLE 设备名称由 Control Surface 库提供（默认：`Control Surface MIDI`）。
- 烧录后，设备会广播 BLE MIDI 服务，并应能在查找 **MIDI over BLE** 的应用中被发现（如 DAW、iOS/macOS 的蓝牙 MIDI 连接界面等）。
- BLE MIDI 控制器**不一定**会作为普通音频/蓝牙设备出现在系统蓝牙设置列表中，这是正常现象。请在 BLE MIDI 主机/应用中检查连接。

## 预编译固件

- 用于 M5Burner 的合并 bin：[`release/m2midi-v1.0.1-cardputer-adv.bin`](release/m2midi-v1.0.1-cardputer-adv.bin)（从地址 `0x0` 开始烧录）。
- M5Burner 发布说明与简介文本：[`PUBLISHING.md`](PUBLISHING.md)。
- 所有版本：<https://github.com/art-8bit/m2midi/releases>。

## 构建与烧录

### 环境要求

- [PlatformIO Core](https://platformio.org/)（`pio`）
- 通过 USB 连接的 Cardputer ADV

### 命令

```bash
# 构建
pio run -e esp32-s3-devkitc-1

# 烧录（请替换为你的端口）
pio run -e esp32-s3-devkitc-1 -t upload --upload-port /dev/ttyACM0

# 串口监视器
pio device monitor -b 115200
```

PlatformIO 环境：`esp32-s3-devkitc-1`（见 [`platformio.ini`](platformio.ini)）。

## 项目结构

```text
.
├── platformio.ini
└── src/
    ├── main.cpp              # setup/loop，初始化与主循环
    ├── config.h              # 引脚、屏幕尺寸、颜色、MIDI/键盘常量
    ├── types.h               # 应用类型/枚举
    ├── app_state.h/.cpp      # 全局状态
    ├── ble_midi_handler.h/.cpp # BLE MIDI（Control Surface）
    ├── matrix_keyboard.h/.cpp  # 74HC595+74HC165 矩阵扫描
    ├── keyboard_map.h        # 内置键盘音符映射
    ├── midi_helpers.h/.cpp   # 音符/标签辅助函数
    ├── menu_logic.h/.cpp     # 菜单逻辑
    ├── play_mode.h/.cpp      # 演奏/音符处理
    └── display.h/.cpp        # UI 绘制
```

## 重要技术说明

### 屏幕方向

对于 M5GFX 0.3.x，Cardputer ADV 的 240x135 横屏方向对应 `rotation=0`。强制设置 `setRotation(1)` 会进入竖屏模式。代码中使用了安全检查：

```cpp
if (M5Cardputer.Display.width() < M5Cardputer.Display.height()) {
    M5Cardputer.Display.setRotation((M5Cardputer.Display.getRotation() + 1) & 3);
}
```

这样可以保持正确的横屏模式。

### BLE 与 arduino-esp32 4.x

在 `arduino-esp32 4.4.0`（platform `espressif32 9.0.0`）中，ESP32-S3 启用了 `CONFIG_BT_NIMBLE_EXT_ADV`。Control Surface `2.1.3` 发行版使用旧版 NimBLE 广播 API（`ble_gap_adv_*`），在该配置下会返回 `BLE_HS_ENOTSUP` —— 协议栈可启动，但广播不会开始，因此设备无法通过 BLE 被发现。

修复方法：使用库作者提供的支持扩展广播（extended advertising）的官方分支：

```ini
lib_deps =
    m5stack/M5Cardputer
    m5stack/M5Unified
    https://github.com/tttapa/Control-Surface.git#esp32-4.0.0
```

参见：https://github.com/tttapa/Control-Surface/issues/1178

### Serial/UART

在生产构建中，`ARDUINO_USB_CDC_ON_BOOT=0`，因此 `Serial` 输出到硬件 UART（UART0），而不是 USB-CDC。如需通过 USB-CDC 查看日志，请使用单独的调试配置并设置 `ARDUINO_USB_CDC_ON_BOOT=1`。

## 调试

烧录后的快速检查：

1. 设备正常启动，并显示 240x135 横屏界面。
2. 状态栏显示 BLE 指示。
3. BLE MIDI 主机/应用可以看到设备（`Control Surface MIDI`）。
4. 按键会发送 Note On/Off 消息。
5. 在演奏模式下按 `Backspace` 可返回菜单并发送 All Notes Off。

如果需要查看 USB 日志，请使用临时调试配置（`ARDUINO_USB_CDC_ON_BOOT=1` 并设置所需的 `CORE_DEBUG_LEVEL`），但日常使用请保持 `platformio.ini` 中的生产设置。

## 许可证

本项目采用 **GNU GPL v3.0 or later** 许可证（SPDX：`GPL-3.0-or-later`）。详见 [`LICENSE`](LICENSE)。

这是一个有意的选择：本项目依赖 [Control Surface](https://github.com/tttapa/Control-Surface)，该库采用 GPL-3.0-or-later 许可，因此衍生构建/固件也必须在兼容条款下分发。
