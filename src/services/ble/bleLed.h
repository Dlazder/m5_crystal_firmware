// BLE LED strip control (Lotus Lantern / ELK-BLEDOM family).

#pragma once
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLERemoteCharacteristic.h>

namespace BleLed {

// True while connected to a strip.
extern bool connected;

inline bool isConnected() { return connected; }

// Connects to the strip with the given MAC address and BLE address type.
// Blocks until connected / failed and discovers the write characteristic.
// Returns true on success.
bool connect(const String& address, uint8_t addressType);

// Disconnects and frees the client. Safe to call when not connected.
void disconnect();

// Raw 9-byte protocol frame.
bool sendFrame(const uint8_t frame[9]);

// Lotus Lantern / ELK-BLEDOM commands.
bool power(bool on);
bool brightness(uint8_t value);                 // 0..100
bool color(uint8_t r, uint8_t g, uint8_t b);    // 0..255 each
bool mode(uint8_t value);                       // effect id (1..13 common)
bool speed(uint8_t value);                      // 0..100

} // namespace BleLed
