#include "ble_midi_handler.h"

// Создаем BLE MIDI устройство
BluetoothMIDI_Interface MIDI_OUTPUT;

void initBleMidi() {
    // Control_Surface.begin() уже инициализирует все MIDI-интерфейсы,
    // включая MIDI_OUTPUT, поэтому повторный begin() не нужен.
    Serial.println("[BLE] MIDI started");
}

bool isBleMidiConnected() {
    return MIDI_OUTPUT.isConnected();
}

void panicAllNotesOff() {

    for (uint8_t ch = 1; ch <= 16; ch++) {

        MIDI_OUTPUT.sendControlChange(
            MIDIAddress(123, Channel(ch)),
            0
        );
    }
}