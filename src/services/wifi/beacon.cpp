#include "wifi.h"
#include <esp_system.h> // esp_random()

namespace Wifi {

// Beacon spam — build and transmit 802.11 beacon frames with an arbitrary SSID
// and a spoofed BSSID. The ieee80211_raw_frame_sanity_check patch
// (system/deauth_patch.h) lets the ESP-IDF accept our raw frames verbatim.

// Generate a random, locally-administered unicast MAC address into `mac`.
void beaconRandomMac(uint8_t* mac) {
	uint32_t a = esp_random();
	uint32_t b = esp_random();
	mac[0] = (uint8_t)(a & 0xFC) | 0x02; // unicast + locally administered
	mac[1] = (uint8_t)(a >> 8);
	mac[2] = (uint8_t)(a >> 16);
	mac[3] = (uint8_t)(a >> 24);
	mac[4] = (uint8_t)b;
	mac[5] = (uint8_t)(b >> 8);
}

// Build a complete 802.11 beacon frame into `buf` (>= 128 bytes) and return
// its total length. Advertises an open ESS carrying `ssid` on `channel`.
static int beaconBuildFrame(uint8_t* buf, const char* ssid,
							const uint8_t* bssid, int channel) {
	int pos = 0;
	int ssidLen = strlen(ssid);
	if (ssidLen > 32) ssidLen = 32;

	// Frame Control: Management, Beacon (subtype 8)
	buf[pos++] = 0x80;
	buf[pos++] = 0x00;
	// Duration
	buf[pos++] = 0x00;
	buf[pos++] = 0x00;
	// Addr1: broadcast destination
	memset(buf + pos, 0xFF, 6); pos += 6;
	// Addr2: source (spoofed BSSID)
	memcpy(buf + pos, bssid, 6); pos += 6;
	// Addr3: BSSID (same as source)
	memcpy(buf + pos, bssid, 6); pos += 6;
	// Sequence Control
	buf[pos++] = 0x00;
	buf[pos++] = 0x00;
	// Timestamp (8 bytes)
	memset(buf + pos, 0, 8); pos += 8;
	// Beacon interval (100 TU = 102.4 ms)
	buf[pos++] = 0x64;
	buf[pos++] = 0x00;
	// Capability Info: ESS + Short Preamble (0x0021, little-endian)
	buf[pos++] = 0x21;
	buf[pos++] = 0x00;

	// SSID IE (tag 0)
	buf[pos++] = 0x00;
	buf[pos++] = (uint8_t)ssidLen;
	memcpy(buf + pos, ssid, ssidLen); pos += ssidLen;

	// Supported Rates IE (tag 1): 1, 2, 5.5, 11, 6, 9, 12, 18 Mbps
	buf[pos++] = 0x01;
	buf[pos++] = 0x08;
	const uint8_t rates[] = { 0x82, 0x84, 0x8B, 0x96, 0x0C, 0x12, 0x18, 0x24 };
	memcpy(buf + pos, rates, 8); pos += 8;

	// DS Parameter Set IE (tag 3): current channel
	buf[pos++] = 0x03;
	buf[pos++] = 0x01;
	buf[pos++] = (uint8_t)channel;

	return pos;
}

// Build and send a single beacon frame advertising `ssid`. `channel` is only
// written into the frame's DS Parameter IE — the radio channel itself is set
// once by the caller (esp_wifi_set_channel), so this stays cheap enough to call
// in a tight burst.
void beaconSendFrame(const char* ssid, const uint8_t* bssid, int channel) {
	uint8_t frame[128];
	int len = beaconBuildFrame(frame, ssid, bssid, channel);
	esp_wifi_80211_tx(WIFI_IF_AP, frame, len, false);
}

} // namespace Wifi
