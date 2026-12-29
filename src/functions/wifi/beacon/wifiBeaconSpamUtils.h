// Shared helpers and state for the beacon-spam screens (random / rickroll /
// dictionary). This file is not a screen — the per-PID loop files live
// alongside it (wifiBeaconSpamMenuLoop.h, wifiBeaconSpamRandomLoop.h, ...),
// mirroring rfRadioUtils.h / nrfRadioUtils.h.

#include "esp_wifi.h"
#include "esp_system.h" // esp_random()

// How many random APs to advertise. Raise this for hundreds of networks — each
// SSID costs ~33 bytes of RAM plus a 6-byte MAC, so 256 costs ~10 KB and 500
// costs ~20 KB. Keep BEACON_SPAM_MAX >= this value (and >= the rickroll count).
#define BEACON_SPAM_RANDOM_COUNT 150
#define BEACON_SPAM_MAX 256

// Beacons sent per loop frame (round-robin through the list). Keeps the frame
// short (~25 ms) so exit stays responsive even with hundreds of SSIDs.
#define BEACON_SPAM_BATCH 24

// Rickroll lyric fragments, spammed as SSIDs.
static const char* const _rickrollSsids[] = {
	"Never gonna give you up",
	"Never gonna let you down",
	"Never gonna run around",
	"Never gonna make you cry",
	"Never gonna say goodbye",
	"Never gonna tell a lie",
};
static const int _rickrollCount = sizeof(_rickrollSsids) / sizeof(_rickrollSsids[0]);

static char _bsSsids[BEACON_SPAM_MAX][33]; // SSID up to 32 chars + NUL
static uint8_t _bsMacs[BEACON_SPAM_MAX][6];
static int _bsCount = 0;
static int _bsIndex = 0;
static int _bsChannel = 1;
static uint32_t _bsSent = 0;

// Fill `out` (capacity `cap`, incl. NUL) with a random printable SSID.
static void _beaconSpamRandomSsid(char* out, int cap) {
	static const char charset[] =
		"abcdefghijklmnopqrstuvwxyz"
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"0123456789-_";
	int len = 6 + (esp_random() % 25);
	if (len > cap - 1) len = cap - 1;
	for (int i = 0; i < len; i++) {
		out[i] = charset[esp_random() % (sizeof(charset) - 1)];
	}
	out[len] = '\0';
}

// Reset the per-session counters and list length.
static void beaconSpamReset() {
	_bsSent = 0;
	_bsIndex = 0;
	_bsCount = 0;
}

// Pick a single fixed channel for the whole session (1-11, universally
// scanned). Hopping channels per frame is what made networks vanish.
static void beaconSpamPickChannel() {
	_bsChannel = 1 + (esp_random() % 11);
}

// Bring up the hidden AP interface used for raw frame injection.
static void beaconSpamStartAp() {
	WiFi.mode(WIFI_AP);
	WiFi.softAP("beacon_spam", "", _bsChannel, 1, 4, false);
	esp_wifi_set_channel(_bsChannel, WIFI_SECOND_CHAN_NONE);
	delay(50);
}

// Load a fresh list of random SSIDs and start the AP.
static void beaconSpamLoadRandom() {
	beaconSpamReset();
	_bsCount = BEACON_SPAM_RANDOM_COUNT;
	for (int i = 0; i < _bsCount; i++) {
		_beaconSpamRandomSsid(_bsSsids[i], sizeof(_bsSsids[i]));
		Wifi::beaconRandomMac(_bsMacs[i]);
	}
	beaconSpamPickChannel();
	beaconSpamStartAp();
}

// Load the rickroll SSIDs and start the AP.
static void beaconSpamLoadRickroll() {
	beaconSpamReset();
	_bsCount = _rickrollCount;
	for (int i = 0; i < _bsCount; i++) {
		strncpy(_bsSsids[i], _rickrollSsids[i], 32);
		_bsSsids[i][32] = '\0';
		Wifi::beaconRandomMac(_bsMacs[i]);
	}
	beaconSpamPickChannel();
	beaconSpamStartAp();
}

// Load dictionary lines (caller-freed) as SSIDs and start the AP.
static void beaconSpamLoadLines(String* lines, int count) {
	beaconSpamReset();
	_bsCount = (count < BEACON_SPAM_MAX) ? count : BEACON_SPAM_MAX;
	for (int i = 0; i < _bsCount; i++) {
		strncpy(_bsSsids[i], lines[i].c_str(), 32);
		_bsSsids[i][32] = '\0';
		Wifi::beaconRandomMac(_bsMacs[i]);
	}
	beaconSpamPickChannel();
	beaconSpamStartAp();
}

// Shared per-frame body: send a batch and draw the status. The list/channel
// must already be populated by one of the beaconSpamLoad* helpers.
static void beaconSpamSend(const char* title) {
	int batch = (_bsCount < BEACON_SPAM_BATCH) ? _bsCount : BEACON_SPAM_BATCH;
	for (int i = 0; i < batch; i++) {
		Wifi::beaconSendFrame(_bsSsids[_bsIndex], _bsMacs[_bsIndex], _bsChannel);
		_bsIndex++;
		if (_bsIndex >= _bsCount) _bsIndex = 0;
		delay(1);
	}
	_bsSent += batch;

	String lines[] = {
		title,
		"APs: " + String(_bsCount),
		"Ch " + String(_bsChannel) + "  sent " + String(_bsSent)
	};
	centeredPrintRows(lines, 3, SMALL_TEXT, true);
	drawSpinner();
	canvas.pushSprite(0, getStatusBarHeight());
}
