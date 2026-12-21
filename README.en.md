# M2MIDI — BLE MIDI Keyboard for M5Stack Cardputer ADV

[Русский](README.md) | **English** | [中文](README.zh-CN.md)

Firmware that turns the **M5Stack Cardputer ADV (ESP32-S3)** into a BLE MIDI controller. The device can be connected as a Bluetooth LE MIDI keyboard (for example, to a DAW or any host that supports BLE MIDI) and played using either the Cardputer ADV's built-in keyboard or an external matrix keyboard.

> **Target device: Cardputer ADV.** The original Cardputer (v1.1) has not been tested; compatibility is not guaranteed.

The project is built with Arduino/PlatformIO and uses the [tttapa/Control Surface](https://github.com/tttapa/Control-Surface) library for BLE MIDI.

## Features

- **BLE MIDI** (Bluetooth Low Energy MIDI) via `Control Surface`.
- **Two note input sources**:
  - Cardputer ADV built-in keyboard;
  - external matrix keyboard (scanned via 74HC595 + 74HC165 shift registers).
- Input source modes: built-in only / matrix only / both.
- On-screen menu settings:
  - octave (`-2 ... +2`);
  - velocity (`0 ... 127`);
  - BLE TX power (`-12 .. +9 dBm`, `N/A`);
  - MIDI channel (`1 ... 16`);
  - keyboard source;
  - matrix keyboard enable/disable.
- 240x135 **landscape** display with double buffering (`M5Canvas`).
- Shows current note, velocity, MIDI note number, BLE status, and battery level.
- Sends `All Notes Off` (CC 123) when leaving Play Mode back to Menu.

## Hardware

- **Board:** M5Stack Cardputer ADV (ESP32-S3).
- **Display:** built-in, 240x135, landscape.
- **Built-in keyboard:** used for playing notes and menu navigation.
- **External matrix (optional):** up to 4 rows × 10 columns (the current firmware reads 8 — see the diagram below).

### Matrix keyboard pins

| Signal | GPIO | Purpose |
|---|---:|---|
| `SR_DATA_OUT` | G3 | DS (data for 74HC595) |
| `SR_CLOCK` | G4 | SH/CP (shared clock) |
| `SR_LATCH_OUT` | G5 | ST/Latch (74HC595) |
| `SR_LOAD_IN` | G6 | PL (parallel load, 74HC165) |
| `SR_DATA_IN` | G13 | Q7 (data from 74HC165) |

Pins are configured in [`src/config.h`](src/config.h).

### Wiring diagram (shift registers)

Minimum parts: one **74HC595** for rows, two **74HC165** for columns, a **74HC14** inverter, and switches at every row/column crossing. Power the registers from **3V3** only, with a common ground with the Cardputer ADV.

```
                            +3V3
                              │
              ┌───────────────┼───────────────┬──────────────┬─────────────┐
            100nF           100nF           100nF         100nF        100nF
              │                │                │             │            │
             GND              GND              GND           GND          GND
           74HC595         74HC165 #1      74HC165 #2      74HC14      (board)

 Cardputer ADV          74HC595 (rows)
 ──────────────          ────────────────────────────────────────────────────
 G3  ─── DS ───────────► 14 DS
 G4  ─── CLK ──────────► 11 SHCP ───────────────────────────► 2 CP (both 165s)
 G5  ─── LATCH ────────► 12 STCP
                         10 /MR ── +3V3
                         13 /OE ── GND
                         Q0..Q3 ────────────────────────────► R0..R3 of matrix

 G6  ─── LOAD ──────────────────────────────────────────────► 1 /PL (both 165s)
 G13 ─── DATA_IN ◄─────────────────────────────────────────── 7 Q7 (165 #2)
                                                            10 DS (165 #2) ◄── 7 Q7 (165 #1)

 165 #1: D0..D7 (pins 3-6, 11-14) ◄── C0..C7 via 74HC14
 165 #2: D0..D1                   ◄── C8..C9 via 74HC14, other inputs ── GND

 Matrix (one switch at each crossing):

                 C0     C1     C2            C7     C8   C9
                  │      │      │             │      │    │
             10kΩ │ 10kΩ │ 10kΩ │     ...     │ 10kΩ │10kΩ │10kΩ   (pull-up to 3V3)
                  │      │      │             │      │    │
      R0 ─────────●──────●──────●──── ... ────●──────●────●
      R1 ─────────●──────●──────●──── ... ────●──────●────●
      R2 ─────────●──────●──────●──── ... ────●──────●────●   (reserved)
      R3 ─────────●──────●──────●──── ... ────●──────●────●   (reserved)

 One column Cx:
     ┌── 10 kΩ ── +3V3
     ├── switches to R0..R3
     └──► 74HC14 ──► Dn (74HC165)
```

**How it works.** The firmware drives one row `LOW` (the others `HIGH`) and reads the columns. A pressed switch pulls its column `LOW`; the 74HC14 turns that into `HIGH` at the 74HC165 input, which the firmware treats as "key pressed". Inactive rows do not affect the read.

**Important:**

- The 74HC14 can be omitted if you invert the read in firmware: `colData = ~colData` in `shiftIn165()`. Then the column connects directly to the 74HC165 input.
- The current firmware reads only 8 bits per scan, so **C8/C9 are not polled** — 8 columns are actually usable. Reading 10 columns requires 16 bits from two cascaded 74HC165s.
- Do not feed 5 V into the 74HC165 inputs — 3V3 only.
- Connect or disconnect the matrix only with power off.

### Matrix map

By default, [`src/config.h`](src/config.h) defines a 4×10 map (values are semitone offsets from `C` in the current octave; `-1` = unused key):

- Row 0 (white keys): `C D E F G A B C D E`
- Row 1 (black keys): `C# D# - F# G# A# - C# D# -`
- Rows 2–3: reserved (`0`, can be reassigned).

## Controls

### Menu

| Key | Action |
|---|---|
| `;` | move up |
| `.` | move down |
| `,` | decrease value |
| `/` | increase value |
| `Enter` | enter Play Mode (`Play Mode` item) |

### Play Mode

| Key/action | Result |
|---|---|
| `A S D F G H J K L ;` | white notes (`C ... E`) |
| `W E T Y U O P` | black notes (`C# ... D#`) |
| Matrix keyboard | notes according to `MATRIX_MAP` |
| `Backspace` | return to menu + All Notes Off |

The current octave applies to both keyboards.

## BLE MIDI

- The BLE device name is provided by Control Surface (default: `Control Surface MIDI`).
- After flashing, the device advertises a BLE MIDI service and should be visible in apps that look for **MIDI over BLE** (DAWs, iOS/macOS MIDI Bluetooth connection dialogs, etc.).
- It is **normal** for a BLE MIDI controller not to appear as a regular audio/Bluetooth device in the OS Bluetooth settings list. Check connectivity from a BLE MIDI host/app.

## Prebuilt firmware

- Merged bin for M5Burner: [`release/m2midi-v1.0.2-cardputer-adv.bin`](release/m2midi-v1.0.2-cardputer-adv.bin) (flash at `0x0`).
- M5Burner publishing guide and description texts: [`PUBLISHING.md`](PUBLISHING.md).
- All releases: <https://github.com/art-8bit/m2midi/releases>.

## Build and Flash

### Requirements

- [PlatformIO Core](https://platformio.org/) (`pio`)
- Cardputer ADV connected via USB

### Commands

```bash
# Build
pio run -e esp32-s3-devkitc-1

# Flash (set your port)
pio run -e esp32-s3-devkitc-1 -t upload --upload-port /dev/ttyACM0

# Serial monitor
pio device monitor -b 115200
```

PlatformIO environment: `esp32-s3-devkitc-1` (see [`platformio.ini`](platformio.ini)).

## Project Structure

```text
.
├── platformio.ini
└── src/
    ├── main.cpp              # setup/loop, initialization, main loop
    ├── config.h              # pins, screen sizes, colors, MIDI/keyboard constants
    ├── types.h               # app types/enums
    ├── app_state.h/.cpp      # global state
    ├── ble_midi_handler.h/.cpp # BLE MIDI (Control Surface)
    ├── matrix_keyboard.h/.cpp  # 74HC595+74HC165 matrix scanning
    ├── keyboard_map.h        # built-in keyboard note mapping
    ├── midi_helpers.h/.cpp   # note/label helpers
    ├── menu_logic.h/.cpp     # menu logic
    ├── play_mode.h/.cpp      # play/note handling
    └── display.h/.cpp        # UI rendering
```

## Important Technical Notes

### Display orientation

For M5GFX 0.3.x on Cardputer ADV, landscape 240x135 corresponds to `rotation=0`. Forcing `setRotation(1)` results in portrait mode. The code uses a safety check instead:

```cpp
if (M5Cardputer.Display.width() < M5Cardputer.Display.height()) {
    M5Cardputer.Display.setRotation((M5Cardputer.Display.getRotation() + 1) & 3);
}
```

This keeps the correct landscape mode.

### BLE and arduino-esp32 4.x

In `arduino-esp32 4.4.0` (platform `espressif32 9.0.0`) for ESP32-S3, `CONFIG_BT_NIMBLE_EXT_ADV` is enabled. Control Surface release `2.1.3` uses legacy NimBLE advertising APIs (`ble_gap_adv_*`), which return `BLE_HS_ENOTSUP` in this configuration — the stack starts, but advertising does not, so the device is not visible over BLE.

Fix: use the library author's official branch with extended advertising support:

```ini
lib_deps =
    m5stack/M5Cardputer
    m5stack/M5Unified
    https://github.com/tttapa/Control-Surface.git#esp32-4.0.0
```

See: https://github.com/tttapa/Control-Surface/issues/1178.

### Serial/UART

In the production build, `ARDUINO_USB_CDC_ON_BOOT=0`, so `Serial` goes to the hardware UART (UART0), not USB-CDC. For USB-CDC debugging, use a separate debug config with `ARDUINO_USB_CDC_ON_BOOT=1`.

## Debugging

Quick check after flashing:

1. The device boots and shows a 240x135 landscape screen.
2. The status bar shows the BLE indicator.
3. A BLE MIDI host/app sees the device (`Control Surface MIDI`).
4. Key presses send Note On/Off messages.
5. `Backspace` in Play Mode returns to Menu and sends All Notes Off.

If you need USB logs, build a temporary debug configuration with `ARDUINO_USB_CDC_ON_BOOT=1` and the desired `CORE_DEBUG_LEVEL`, but use the production settings from `platformio.ini` for normal use.

## License

This project is licensed under **GNU GPL v3.0 or later** (SPDX: `GPL-3.0-or-later`). See [`LICENSE`](LICENSE).

This is an intentional choice: the project depends on [Control Surface](https://github.com/tttapa/Control-Surface), which is licensed under GPL-3.0-or-later, so derivative builds/firmware must be distributed under compatible terms.
