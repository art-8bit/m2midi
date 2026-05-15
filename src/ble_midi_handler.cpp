#include "ble_midi_handler.h"

// Создаем BLE MIDI устройство
BluetoothMIDI_Interface MIDI_OUTPUT;

void initBleMidi() {

    MIDI_OUTPUT.begin();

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