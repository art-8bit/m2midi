/**
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║   M5Stack Cardputer ADV — BLE MIDI Keyboard с матрицей                    ║
 * ║   ПЕРЕПИСАНО на tttapa/Control Surface                                   ║
 * ║                                                                          ║
 * ║   Основные модули:                                                       ║
 * ║   • config.h - константы и конфигурация                                  ║
 * ║   • types.h - типы данных                                                ║
 * ║   • app_state.h/cpp - глобальное состояние                               ║
 * ║   • matrix_keyboard.h/cpp - матричная клавиатура                         ║
 * ║   • keyboard_map.h - маппинг встроенной клавиатуры                        ║
 * ║   • ble_midi_handler.h/cpp - работа с BLE MIDI (Control Surface)         ║
 * ║   • midi_helpers.h/cpp - вспомогательные функции MIDI                    ║
 * ║   • display.h/cpp - рисование UI                                         ║
 * ║   • menu_logic.h/cpp - логика меню                                       ║
 * ║   • play_mode.h/cpp - логика режима игры                                 ║
 * ║                                                                          ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */

#include <Arduino.h>
// Сообщаем Arduino-фреймворку, что BLE используется: без этого initArduino()
// освобождает память BLE, и nimble_port_init() падает в btdm_controller_init().
#include <esp32-hal-alloc-ble-mem.h>
#include <M5Cardputer.h>
#include <M5Unified.h>

// M5Cardputer определяет макрос SHIFT, конфликтующий с Control Surface
#ifdef SHIFT
#undef SHIFT
#endif

#include <Control_Surface.h>

// Наши модули
#include "config.h"
#include "types.h"
#include "app_state.h"
#include "ble_midi_handler.h"
#include "matrix_keyboard.h"
#include "keyboard_map.h"
#include "midi_helpers.h"
#include "display.h"
#include "menu_logic.h"
#include "play_mode.h"

// ═══════════════════════════════════════════════════════════════════════════
//  SETUP
// ═══════════════════════════════════════════════════════════════════════════

void setup() {
    // ──────────────────────────────────────────────────────────────
    //  ИНИЦИАЛИЗАЦИЯ ОБОРУДОВАНИЯ
    // ──────────────────────────────────────────────────────────────
    Serial.begin(115200);
    delay(500);
    
    Serial.println("\n\n[BOOT] ════════════════════════════════════════════════════════");
    Serial.println("[BOOT] Cardputer BLE MIDI Keyboard + Matrix");
    Serial.println("[BOOT] Using tttapa/Control Surface");
    Serial.printf("[BOOT] CPU Frequency: %u MHz\n", getCpuFrequencyMhz());

    // ──────────────────────────────────────────────────────────────
    //  M5STACK ИНИЦИАЛИЗАЦИЯ
    // ──────────────────────────────────────────────────────────────
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);

    // Cardputer ADV сразу стартует в альбомном режиме 240x135. Номер rotation для
    // этой ориентации изменился в M5GFX 0.3.0: было 1, стало 0. Поэтому не
    // задаём константу, а просто страхуемся, если экран оказался вертикальным.
    if (M5Cardputer.Display.width() < M5Cardputer.Display.height()) {
        M5Cardputer.Display.setRotation((M5Cardputer.Display.getRotation() + 1) & 3);
    }
    M5Cardputer.Display.setBrightness(120);
    Serial.printf("[HW] Display %dx%d rotation=%u\n",
                  M5Cardputer.Display.width(), M5Cardputer.Display.height(),
                  M5Cardputer.Display.getRotation());

    // Экран загрузки
    M5Cardputer.Display.fillScreen(C_BG);
    M5Cardputer.Display.setTextColor(C_ACCENT);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setCursor(40, 40);
    M5Cardputer.Display.print("Initializing...");
    M5Cardputer.Display.setCursor(30, 60);
    M5Cardputer.Display.print("Control Surface BLE");
    M5Cardputer.Display.setCursor(50, 75);
    M5Cardputer.Display.print("+ Matrix Keyboard");

    // ──────────────────────────────────────────────────────────────
    //  ХОЛСТ ДЛЯ ДВОЙНОЙ БУФЕРИЗАЦИИ
    // ──────────────────────────────────────────────────────────────
    // M5Canvas по умолчанию выделяет спрайт в PSRAM, которого нет на Cardputer ADV
    g_canvas.setPsram(false);
    // Холст рисуем в альбомной ориентации 240x135 и выводим на дисплей без
    // дополнительного поворота.
    g_canvas.setRotation(0);
    g_canvas.createSprite(SCREEN_W, SCREEN_H);
    g_canvas.setTextWrap(false);
    Serial.printf("[HW] Canvas %dx%d parent=%p display=%p\n",
                  g_canvas.width(), g_canvas.height(),
                  (void *)g_canvas.getParent(), (void *)&M5Cardputer.Display);

    // ──────────────────────────────────────────────────────────────
    //  ИНИЦИАЛИЗАЦИЯ СДВИГОВЫХ РЕГИСТРОВ
    // ──────────────────────────────────────────────────────────────
    initShiftRegisters();
    Serial.println("[HW] Shift Registers initialized");

    // ──────────────────────────────────────────────────────────────
    //  CONTROL SURFACE ИНИЦИАЛИЗАЦИЯ
    // ──────────────────────────────────────────────────────────────
    Control_Surface.begin();
    Serial.println("[CS] Control Surface initialized");

    // ──────────────────────────────────────────────────────────────
    //  BLE MIDI ИНИЦИАЛИЗАЦИЯ (через Control Surface)
    // ──────────────────────────────────────────────────────────────
    initBleMidi();
    Serial.println("[BLE] BLE MIDI initialized");

    // ──────────────────────────────────────────────────────────────
    //  БАТАРЕЯ
    // ──────────────────────────────────────────────────────────────
    g_cached_bat = M5Cardputer.Power.getBatteryLevel();
    Serial.printf("[POWER] Battery: %d%%\n", g_cached_bat);

    // ──────────────────────────────────────────────────────────────
    //  ГОТОВО
    // ──────────────────────────────────────────────────────────────
    g_needRedraw = true;
    Serial.println("[BOOT] ════════════════════════════════════════════════════════");
    Serial.println("[BOOT] Ready! Press Enter to play");
    Serial.println();
}

// ═══════════════════════════════════════════════════════════════════════════
//  LOOP
// ═══════════════════════════════════════════════════════════════════════════

void loop() {
    // ════════════════════════════════════════════════════════════
    //  M5STACK И KEYBOARD UPDATE
    // ════════════════════════════════════════════════════════════
    M5Cardputer.update();
    
    // ════════════════════════════════════════════════════════════
    //  CONTROL SURFACE UPDATE (важно для BLE!)
    // ════════════════════════════════════════════════════════════
    Control_Surface.loop();

    unsigned long now = millis();

    // ════════════════════════════════════════════════════════════
    //  БАТАРЕЯ (обновляем периодически)
    // ════════════════════════════════════════════════════════════
    if (now - g_last_bat_ms >= BAT_INTERVAL) {
        int bat = M5Cardputer.Power.getBatteryLevel();
        if (bat != g_cached_bat) {
            g_cached_bat  = bat;
            g_needRedraw = true;
        }
        g_last_bat_ms = now;
    }

    // ════════════════════════════════════════════════════════════
    //  МАТРИЧНАЯ КЛАВИАТУРА (сканируем если включена)
    // ════════════════════════════════════════════════════════════
    bool matrixChanged = false;
    if (g_matrix_enabled) {
        matrixChanged = scanMatrixKeyboard();
    }

    // ════════════════════════════════════════════════════════════
    //  ОБРАБОТКА ВХОДОВ ПО РЕЖИМАМ
    // ════════════════════════════════════════════════════════════

    if (g_appMode == AppMode::MENU) {
        // ══════════════════════════════════════════════════════
        //  РЕЖИМ МЕНЮ
        // ══════════════════════════════════════════════════════
        if (handleMenuInput(now)) {
            g_needRedraw = true;
        }
    } 
    else /* AppMode::PLAY */ {
        // ══════════════════════════════════════════════════════
        //  РЕЖИМ ИГРЫ
        // ══════════════════════════════════════════════════════
        if (handlePlayMode(now, matrixChanged)) {
            g_needRedraw = true;
        }
    }

    // ════════════════════════════════════════════════════════════
    //  ПЕРЕРИСОВКА ЭКРАНА
    // ════════════════════════════════════════════════════════════
    if (g_needRedraw) {
        redraw();
    }

    // ════════════════════════════════════════════════════════════
    //  НЕБОЛЬШАЯ ЗАДЕРЖКА ДЛЯ СТАБИЛЬНОСТИ
    // ════════════════════════════════════════════════════════════
    delay(12);
}
