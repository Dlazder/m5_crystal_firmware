// BLE service — raw advertising for beacon spam. Mirrors the Wi-Fi beacon spam
// (services/wifi/beacon.cpp): build an advertising payload carrying an arbitrary
// device name under a freshly spoofed MAC, air it briefly, then move on.

#pragma once
#include <Arduino.h>
#include <esp_gap_ble_api.h>

namespace BleSpam {

// Idempotent: starts the BLE stack (controller + Bluedroid) once. Frees the SD
// and LittleFS caches first — Bluedroid needs a large contiguous block of
// internal RAM, and on PSRAM-less boards that is the difference between init
// succeeding and heap exhaustion.
// Returns true once the stack is ready to advertise.
bool begin();

// Stops any in-flight advertising. Called on screen exit.
void stop();

// Generate a random non-resolvable private BLE address into mac[6].
void randomMac(uint8_t mac[6]);

// Optional callback invoked periodically while the beacon is on air, so callers
// can keep UI animations alive during the blocking air time.
typedef void (*AirTickFn)();

// Advertise `name` (truncated to BLE's 26-byte complete-name limit) under a
// fresh random MAC for `airMs` milliseconds. Blocks for roughly airMs so the
// beacon airs repeatedly before we rotate to the next name. If `onAir` is set,
// it is called every ~22 ms during that wait.
// Returns true on success.
bool advertise(const char* name, uint32_t airMs, AirTickFn onAir = nullptr);

// Total beacons sent this session (for the UI).
extern uint32_t sent;

} // namespace BleSpam
