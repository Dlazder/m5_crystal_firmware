#pragma once
// nRF24L01(+) 2.4 GHz transceiver service.
//
// Minimal register-level driver over the global Arduino `SPI` (shared with the SD
// card, never active at the same time). Only what the scanner needs: probe the
// chip, hop channels and read the received-power-detector (RPD) flag.

#include <Arduino.h>
#include "../../hal/nrfPins.h"

namespace NRF24 {

constexpr uint8_t CHANNEL_COUNT = 126; // channel n = 2400 + n MHz

// Initialises SPI and probes the chip. Returns true when an nRF24 answers.
// Leaves it powered up as a 2 Mbps receiver with CE low (standby).
bool begin(uint8_t csn = NRF_CSN_PIN, uint8_t sck = NRF_SCK_PIN,
					uint8_t mosi = NRF_MOSI_PIN, uint8_t miso = NRF_MISO_PIN,
					uint8_t ce = NRF_CE_PIN);

// Powers the chip down and releases the SPI pins so they can be reused.
void end();

bool isConnected();

// Listens on `channel` (0..125) for ~130 us and returns true if a carrier
// stronger than about -64 dBm was seen (the chip's RPD threshold).
bool carrierOnChannel(uint8_t channel);

// --- Continuous carrier (jammer) -------------------------------------------
// Mirrors the well-known RF24 startConstCarrier() sequence: the chip is put in
// TX mode with CONT_WAVE + PLL_LOCK set, a dummy payload is loaded, and CE high
// makes it transmit a constant unmodulated carrier at full power on `channel`.

/// Switches to constant-wave TX on `channel` (0..125) at maximum power.
/// The chip must have been begun first.
void carrierBegin(uint8_t channel);

/// Re-tunes the running carrier to `channel` without interrupting TX.
void carrierSetChannel(uint8_t channel);

/// Stops the carrier and powers the radio down. Leaves the service begun so
/// end() still releases the SPI bus cleanly.
void carrierEnd();

} // namespace NRF24
