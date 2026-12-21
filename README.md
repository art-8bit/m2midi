# M2MIDI — BLE MIDI-клавиатура для M5Stack Cardputer ADV

[English](README.en.md) | **Русский** | [中文](README.zh-CN.md)

Прошивка превращает **M5Stack Cardputer ADV (ESP32-S3)** в BLE MIDI-контроллер. Устройство можно подключать как MIDI-клавиатуру по Bluetooth LE (например, к DAW/хосту, поддерживающему BLE MIDI) и играть нотами как со встроенной клавиатуры Cardputer ADV, так и с внешней матричной клавиатуры.

> **Целевое устройство — Cardputer ADV.** На обычном Cardputer (v1.1) прошивка не тестировалась, совместимость не гарантируется.

Проект написан на Arduino/PlatformIO и использует библиотеку [tttapa/Control Surface](https://github.com/tttapa/Control-Surface) для BLE MIDI.

## Возможности

- **BLE MIDI** (Bluetooth Low Energy MIDI) через `Control Surface`.
- **Два источника нот**:
  - встроенная клавиатура Cardputer ADV;
  - внешняя матричная клавиатура (сканирование через сдвиговые регистры 74HC595 + 74HC165).
- Режимы источника: только встроенная / только матрица / обе сразу.
- Настройки в меню на экране:
  - октава (`-2 ... +2`);
  - velocity (`0 ... 127`);
  - мощность BLE TX (`-12 .. +9 dBm`, `N/A`);
  - MIDI-канал (`1 ... 16`);
  - источник клавиатуры;
  - включение/выключение матричной клавиатуры.
- Экран 240x135 в **ландшафтной** ориентации с двойной буферизацией (`M5Canvas`).
- Отображение текущей ноты, velocity, MIDI-номера, статуса BLE и заряда батареи.
- `All Notes Off` (CC 123) при выходе из режима игры в меню.

## Аппаратная часть

- **Плата:** M5Stack Cardputer ADV (ESP32-S3).
- **Дисплей:** встроенный, 240x135, landscape.
- **Встроенная клавиатура:** используется для игры и управления меню.
- **Внешняя матрица (опционально):** до 4 строк × 10 столбцов.

### Пины матричной клавиатуры

| Сигнал | GPIO | Назначение |
|---|---:|---|
| `SR_DATA_OUT` | G3 | DS (данные для 74HC595) |
| `SR_CLOCK` | G4 | SH/CP (общий такт) |
| `SR_LATCH_OUT` | G5 | ST/Latch (74HC595) |
| `SR_LOAD_IN` | G6 | PL (parallel load, 74HC165) |
| `SR_DATA_IN` | G13 | Q7 (данные от 74HC165) |

Пины настраиваются в [`src/config.h`](src/config.h).

### Карта матрицы

По умолчанию в [`src/config.h`](src/config.h) задана карта 4×10 (значения — смещение в полутонах от `C` текущей октавы, `-1` = клавиша не используется):

- Ряд 0 (белые): `C D E F G A B C D E`
- Ряд 1 (чёрные): `C# D# - F# G# A# - C# D# -`
- Ряды 2–3: резерв (`0`, можно переназначить).

## Управление

### Меню

| Клавиша | Действие |
|---|---|
| `;` (I) | вверх по меню |
| `.` (K) | вниз по меню |
| `,` (J) | уменьшить значение |
| `/` (L) | увеличить значение |
| `Enter` | войти в Play Mode (пункт `Play Mode`) |

### Режим игры (Play Mode)

| Клавиша/действие | Результат |
|---|---|
| `A S D F G H J K L ;` | белые ноты (`C ... E`) |
| `W E T Y U O P` | чёрные ноты (`C# ... D#`) |
| Матричная клавиатура | ноты согласно `MATRIX_MAP` |
| `Backspace` | выход в меню + All Notes Off |

Текущая октава применяется к обеим клавиатурам.

## BLE MIDI

- Имя BLE-устройства задаётся библиотекой Control Surface (по умолчанию: `Control Surface MIDI`).
- После прошивки устройство рекламирует BLE MIDI-сервис и должно быть видно в приложениях, которые ищут **MIDI over BLE** (DAW, MIDI-подключения на iOS/macOS, и т.п.).
- Это **нормально**, что BLE MIDI-контроллер может не отображаться как обычное аудио/Bluetooth-устройство в общем списке Bluetooth ОС. Проверять подключение лучше из MIDI-приложения/хоста BLE MIDI.

## Готовые прошивки

- Готовый слитый bin для M5Burner: [`release/m2midi-v1.0.0-cardputer-adv.bin`](release/m2midi-v1.0.0-cardputer-adv.bin) (записывать с адреса `0x0`).
- Инструкция по публикации в M5Burner и тексты описаний: [`PUBLISHING.md`](PUBLISHING.md).
- Все релизы: <https://github.com/art-8bit/m2midi/releases>.

## Сборка и прошивка

### Требования

- [PlatformIO Core](https://platformio.org/) (`pio`)
- USB-подключение Cardputer ADV

### Команды

```bash
# Сборка
pio run -e esp32-s3-devkitc-1

# Прошивка (укажите свой порт)
pio run -e esp32-s3-devkitc-1 -t upload --upload-port /dev/ttyACM0

# Монитор порта
pio device monitor -b 115200
```

Окружение PlatformIO: `esp32-s3-devkitc-1` (см. [`platformio.ini`](platformio.ini)).

## Структура проекта

```text
.
├── platformio.ini
└── src/
    ├── main.cpp              # setup/loop, инициализация, главный цикл
    ├── config.h              # пины, размеры экрана, цвета, MIDI/клавиатурные константы
    ├── types.h               # типы/enum'ы приложения
    ├── app_state.h/.cpp      # глобальное состояние
    ├── ble_midi_handler.h/.cpp # BLE MIDI (Control Surface)
    ├── matrix_keyboard.h/.cpp  # сканирование матрицы 74HC595+74HC165
    ├── keyboard_map.h        # маппинг встроенной клавиатуры на ноты
    ├── midi_helpers.h/.cpp   # преобразование ноты/метки
    ├── menu_logic.h/.cpp     # логика меню
    ├── play_mode.h/.cpp      # обработка игры/нотов
    └── display.h/.cpp        # отрисовка UI
```

## Важные технические замечания

### Ориентация дисплея

Для M5GFX 0.3.x у Cardputer ADV альбомная ориентация 240x135 соответствует `rotation=0`. Жёсткая установка `setRotation(1)` даёт портретный режим. В коде используется проверка:

```cpp
if (M5Cardputer.Display.width() < M5Cardputer.Display.height()) {
    M5Cardputer.Display.setRotation((M5Cardputer.Display.getRotation() + 1) & 3);
}
```

Это сохраняет корректный landscape-режим.

### BLE и arduino-esp32 4.x

В `arduino-esp32 4.4.0` (platform `espressif32 9.0.0`) для ESP32-S3 включён `CONFIG_BT_NIMBLE_EXT_ADV`. Релиз Control Surface `2.1.3` использует legacy NimBLE advertising API (`ble_gap_adv_*`), которые в такой конфигурации возвращают `BLE_HS_ENOTSUP` — стек поднимается, но реклама не стартует и устройство не видно по BLE.

Исправление: использовать официальную ветку автора библиотеки с поддержкой ext advertising:

```ini
lib_deps =
    m5stack/M5Cardputer
    m5stack/M5Unified
    https://github.com/tttapa/Control-Surface.git#esp32-4.0.0
```

См. обсуждение: https://github.com/tttapa/Control-Surface/issues/1178.

### Serial/UART

В production-сборке `ARDUINO_USB_CDC_ON_BOOT=0`, поэтому `Serial` идёт в аппаратный UART (UART0), а не в USB-CDC. Для отладки по USB-CDC нужен отдельный debug-конфиг с `ARDUINO_USB_CDC_ON_BOOT=1`.

## Отладка

Быстрая проверка после прошивки:

1. Устройство загружается и показывает экран в landscape 240x135.
2. В статус-баре отображается индикатор BLE.
3. В MIDI-приложении/хосте BLE MIDI появляется устройство (`Control Surface MIDI`).
4. Нажатия на клавиши отправляют Note On/Off.
5. `Backspace` в Play Mode возвращает в меню и отправляет All Notes Off.

Если нужно смотреть логи по USB, собирайте временную debug-конфигурацию с `ARDUINO_USB_CDC_ON_BOOT=1` и нужным `CORE_DEBUG_LEVEL`, но для обычной работы используйте production-настройки из `platformio.ini`.

## Лицензия

Проект распространяется по лицензии **GNU GPL v3.0 or later** (SPDX: `GPL-3.0-or-later`). См. файл [`LICENSE`](LICENSE).

Это осознанный выбор: проект зависит от [Control Surface](https://github.com/tttapa/Control-Surface), который распространяется под GPL-3.0-or-later, поэтому производные сборки/прошивки должны распространяться на совместимых условиях.
