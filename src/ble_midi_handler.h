#ifndef BLE_MIDI_HANDLER_H
#define BLE_MIDI_HANDLER_H

#include <Arduino.h>

#ifdef SHIFT
#undef SHIFT
#endif

#include <Control_Surface.h>

#include <esp_bt.h>

typedef struct BLEPwrEntry {
    const char* label;
    esp_power_level_t value;
} BLEPwrEntry;

// Глобальный BLE MIDI интерфейс
extern BluetoothMIDI_Interface MIDI_OUTPUT;
  
static constexpr BLEPwrEntry BLE_PWR_TABLE[] = {
    {"-12dBm", ESP_PWR_LVL_N12},
    {"  0dBm", ESP_PWR_LVL_N0 },
    {" +9dBm", ESP_PWR_LVL_P9 },
};
static constexpr int BLE_PWR_COUNT = 3;
// Функции
void initBleMidi();
bool isBleMidiConnected();
void panicAllNotesOff();

#endif