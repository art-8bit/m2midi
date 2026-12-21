# Публикация M2MIDI в M5Burner

Версия пакета: **1.0.2**. Репозиторий: <https://github.com/art-8bit/m2midi>.

**Целевое устройство: M5Stack Cardputer ADV.** Обычный Cardputer (v1.1) не тестировался — не заявляйте совместимость с ним.

## Какой `.bin` прикладывать

| Файл | Что это | Куда заливать |
|---|---|---|
| `release/m2midi-v1.0.2-cardputer-adv.bin` | **Основной файл.** Слитый образ: bootloader `0x0`, таблица разделов `0x8000`, `boot_app0` `0xE000`, приложение `0x10000` | **Адрес `0x0`**. Прикладывать к M5Burner **Publish** и к GitHub Release |
| `release/firmware/firmware_0x10000.bin` | Только приложение | `0x10000` — для обновления через PlatformIO/OTA, **не** как единственный файл в M5Burner |
| `release/firmware/bootloader_0x0.bin`, `partitions_0x8000.bin`, `boot_app0_0xe000.bin` | Отдельные сегменты | Только для ручной прошивки по адресам |
| `release/m5burner.json` + `release/firmware/` | Пакет в формате каталога M5Stack-Firmware | Для публикации в каталоге или локального импорта в M5Burner |

Прошивка слитого образа вручную:

```bash
esptool --chip esp32s3 write-flash 0x0 release/m2midi-v1.0.2-cardputer-adv.bin
```

`release/m2midi-v1.0.2-cardputer-adv.bin` собран из тех же четырёх файлов, которые PlatformIO пишет при `pio run -t upload`; адреса совпадают на 100%. M5Stack в документации рекомендует файл, полученный через встроенный **Firmware Exporter** M5Burner — если M5Burner откажет в приёме наш bin, прошейте прошивку на устройство, сделайте `USER CUSTOM → Firmware Exporter` и приложите экспортированный файл.

## Поля формы M5Burner → USER CUSTOM → Publish

| Поле | Значение |
|---|---|
| `Name` | `M2MIDI` |
| `Version` | `1.0.2` |
| `Device Type` | `Cardputer-Adv` |
| `Github` | `https://github.com/art-8bit/m2midi` |
| `FirmWare` | `release/m2midi-v1.0.2-cardputer-adv.bin` |
| `Cover` | PNG/JPG, горизонтальный; скриншот экрана 240x135 или фото Cardputer ADV с клавиатурой |
| `Description` | один из вариантов ниже |

### Короткое описание — Русский

> BLE MIDI-клавиатура для M5Stack Cardputer ADV. Играйте нотами со встроенной клавиатуры или внешней матрицы (74HC595/74HC165). На экране настраиваются октава, velocity, MIDI-канал и мощность BLE. Исходники: https://github.com/art-8bit/m2midi

### Короткое описание — English

> BLE MIDI keyboard for M5Stack Cardputer ADV. Play notes from the built-in keyboard or an optional 74HC595/74HC165 matrix. On-screen octave, velocity, MIDI channel and BLE TX power settings. Source: https://github.com/art-8bit/m2midi

### Короткое описание — 中文

> 适用于 M5Stack Cardputer ADV 的 BLE MIDI 键盘。可用内置键盘或外接矩阵键盘（74HC595/74HC165）演奏，屏幕内可设置八度、力度、MIDI 通道和 BLE 发射功率。源码：https://github.com/art-8bit/m2midi

## Пошагово

1. В M5Burner нажмите логин в правом верхнем углу и войдите в аккаунт M5Stack Community.
2. Слева внизу `USER CUSTOM` → `Publish`.
3. Заполните поля таблицы выше, приложите `m2midi-v1.0.2-cardputer-adv.bin` и обложку.
4. `Upload`. После успешной загрузки firmware появится в списке.

> Не указывайте `Cardputer` в `Device Type` и в описании: прошивка предназначена для **Cardputer ADV**.
5. Кнопки `Detail` (редактирование), `Publish` (сделать публичной), `Share` (получить Share Code для `Share Burn`).

## Проверка перед публикацией

```bash
pio run -e esp32-s3-devkitc-1
python3 tools/make_release.py
sha256sum -c release/SHA256SUMS
```

Затем прошейте `release/m2midi-v1.0.2-cardputer-adv.bin` и проверьте на железе:

- экран 240x135 в горизонтальной ориентации;
- BLE MIDI видно в MIDI-хосте/DAW (`Control Surface MIDI`);
- клавиши отправляют Note On/Off;
- `Backspace` в Play Mode возвращает в меню и выключает все ноты.

## Публикация в каталоге M5Stack-Firmware (необязательно)

Каталог <https://github.com/m5stack/M5Stack-Firmware> принимает структуру:

```text
m5burner.json
firmware/
  bootloader_0x0.bin
  partitions_0x8000.bin
  boot_app0_0xe000.bin
  firmware_0x10000.bin
```

Готовые файлы уже лежат в `release/`. Для попадания в общий каталог нужно сделать fork `M5Stack-Firmware`, добавить свой репозиторий в `firmware-repo.list` и отправить PR. Для локального использования достаточно `USER CUSTOM` → импорт пакета.

## Текст GitHub Release v1.0.2

**RU**

> Исправлены подсказки кнопок в нижней части меню: теперь указаны реальные клавиши `;`/`.` (навигация) и `,`/`/` (значение) вместо `I`/`K` и `J`/`L`. Функциональность не изменена.
> 
> Первый публичный релиз.
> - Дисплей Cardputer ADV работает в горизонтальной ориентации 240x135.
> - Восстановлена BLE-реклама на arduino-esp32 4.x (переход на ветку Control Surface `esp32-4.0.0`): устройство снова находится как BLE MIDI.
> - Подробная документация на русском, английском и китайском языках.
> - Добавлена лицензия GPL-3.0-or-later.
> - Готовый слитый bin для M5Burner: прошивка с адреса `0x0`.

**EN**

> Fixed the key hints at the bottom of the menu: they now show the real keys `;`/`.` (navigation) and `,`/`/` (value) instead of `I`/`K` and `J`/`L`. No functional changes.
> 
> First public release.
> - Cardputer ADV display runs in 240x135 landscape orientation.
> - BLE advertising restored on arduino-esp32 4.x (Control Surface `esp32-4.0.0` branch): the device is discoverable as BLE MIDI again.
> - Documentation in Russian, English and Chinese.
> - GPL-3.0-or-later license added.
> - Merged bin for M5Burner included: flash at `0x0`.

## Выпуск следующей версии

1. Изменить `VERSION`.
2. `pio run -e esp32-s3-devkitc-1`.
3. `python3 tools/make_release.py` (скрипт сам проверит адреса сегментов и посчитает SHA-256).
4. Закоммитить `VERSION` и `release/`, сделать тег `vX.Y.Z` и GitHub Release с вложенным `release/m2midi-vX.Y.Z-cardputer-adv.bin`.
5. Обновить short description и version в форме M5Burner.
