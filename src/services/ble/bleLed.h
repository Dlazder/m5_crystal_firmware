// BLE LED strip control (Lotus Lantern / ELK-BLEDOM family).

#pragma once
#include <Arduino.h>
#include <BLEDevice.h>

namespace BleLed {

// Result of a connection attempt, used to show which stage failed.
enum ConnectStatus : uint8_t {
	CONNECT_OK = 0,
	CONNECT_FAILED,      // link was never established
	SERVICE_NOT_FOUND,   // linked, but no FFF0 / FFE0 service
	CHAR_NOT_FOUND,      // service found, but no writable characteristic
	CONNECT_PENDING,     // still connecting
	CONNECT_CANCELLED,   // aborted by the user
};

// True while connected to a strip.
extern bool connected;

inline bool isConnected() { return connected; }

// Starts a connection attempt without blocking; call pollConnect() every frame
// while the spinner is shown. Retries with the other address type on link fail.
void startConnect(const String& address, uint8_t addressType);

// Advances the connection state machine and returns its current result.
ConnectStatus pollConnect();

// Aborts an in-progress connection attempt and frees the pending link.
void cancelConnect();

// Disconnects and frees the active link. Safe to call when not connected.
void disconnect();

// Address type that worked for the active (or last) connection.
uint8_t connectedAddressType();

// Raw 9-byte protocol frame.
bool sendFrame(const uint8_t frame[9]);

// Lotus Lantern / ELK-BLEDOM commands.
bool power(bool on);
bool brightness(uint8_t value);                 // 0..100
bool color(uint8_t r, uint8_t g, uint8_t b);    // 0..255 each
bool mode(uint8_t value);                       // effect id (1..13 common)
bool speed(uint8_t value);                      // 0..100

} // namespace BleLed
