// Shared helpers and state for the BLE beacon-spam screens (random / rickroll /
// dictionary / custom). This file is not a screen — the per-PID loop files live
// alongside it (bleSpamMenuLoop.h, bleSpamRandomLoop.h, ...), mirroring the
// Wi-Fi beacon spam (wifiBeaconSpamUtils.h).
//
// Unlike the Wi-Fi version, the name list is heap-allocated: the ESP32's
// .dram0.bss (static data) is already at its limit, so a static 256x27 name
// table would not link. The heap has room after BleSpam::begin() frees the SD
// and LittleFS caches.

#include "esp_system.h" // esp_random()

// How many random names to advertise (each costs ~27 bytes of heap).
#define BLE_SPAM_RANDOM_COUNT 150
#define BLE_SPAM_MAX 256

// Airing time per beacon (ms). Each name is advertised under a fresh MAC for
// this long before rotating to the next name. Scanners only sample the air
// intermittently (phone BLE scans are short and periodic), so a name that lives
// for just one or two advertising events is often missed entirely. 250 ms gives
// roughly 10-12 advertising events per name at the 20 ms interval below, which
// is what makes new spoofed devices actually show up in nearby scans.
#define BLE_SPAM_AIR_MS 250

// Rickroll lyric fragments, spammed as device names.
static const char* const _bleRickrollNames[] = {
	"Never gonna give you up",
	"Never gonna let you down",
	"Never gonna run around",
	"Never gonna make you cry",
	"Never gonna say goodbye",
	"Never gonna tell a lie",
};
static const int _bleRickrollCount = sizeof(_bleRickrollNames) / sizeof(_bleRickrollNames[0]);

// Flat heap buffer: _bleSpamCount names of up to 26 chars + NUL each.
static char* _bleSpamNames = nullptr;
static int _bleSpamCount = 0;
static int _bleSpamIndex = 0;
static uint32_t _bleSpamSent = 0;

static char* _bleSpamNameAt(int i) { return _bleSpamNames + i * 27; }

// Free the name buffer (if any) and reset the per-session counters.
static void bleSpamReset() {
	if (_bleSpamNames) { delete[] _bleSpamNames; _bleSpamNames = nullptr; }
	_bleSpamSent = 0;
	_bleSpamIndex = 0;
	_bleSpamCount = 0;
}

// Stop advertising and release the name buffer. Called on screen exit.
static void bleSpamCleanup() {
	BleSpam::stop();
	bleSpamReset();
}

// Fill `out` (capacity `cap`, incl. NUL) with a random printable name.
static void _bleSpamRandomName(char* out, int cap) {
	static const char charset[] =
		"abcdefghijklmnopqrstuvwxyz"
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"0123456789-_";
	int len = 6 + (esp_random() % 20); // 6..25 chars, fits the 26-byte limit
	if (len > cap - 1) len = cap - 1;
	for (int i = 0; i < len; i++) {
		out[i] = charset[esp_random() % (sizeof(charset) - 1)];
	}
	out[len] = '\0';
}

// Copy `src` into `out[27]`, truncating to BLE's 26-byte complete-name limit.
static void _bleSpamCopyName(char out[27], const char* src) {
	strncpy(out, src, 26);
	out[26] = '\0';
}

// Allocate the name buffer for `count` names. Returns false on OOM (list left empty).
static bool _bleSpamAlloc(int count) {
	_bleSpamNames = new char[count * 27];
	return _bleSpamNames != nullptr;
}

// Load a fresh list of random names and start the BLE stack.
static void bleSpamLoadRandom() {
	bleSpamReset();
	_bleSpamCount = BLE_SPAM_RANDOM_COUNT;
	if (!_bleSpamAlloc(_bleSpamCount)) { _bleSpamCount = 0; return; }
	for (int i = 0; i < _bleSpamCount; i++) {
		_bleSpamRandomName(_bleSpamNameAt(i), 27);
	}
	BleSpam::begin();
}

// Load the rickroll names and start the BLE stack.
static void bleSpamLoadRickroll() {
	bleSpamReset();
	_bleSpamCount = _bleRickrollCount;
	if (!_bleSpamAlloc(_bleSpamCount)) { _bleSpamCount = 0; return; }
	for (int i = 0; i < _bleSpamCount; i++) {
		_bleSpamCopyName(_bleSpamNameAt(i), _bleRickrollNames[i]);
	}
	BleSpam::begin();
}

// Load dictionary lines (caller-freed) as names and start the BLE stack.
static void bleSpamLoadLines(String* lines, int count) {
	bleSpamReset();
	_bleSpamCount = (count < BLE_SPAM_MAX) ? count : BLE_SPAM_MAX;
	if (!_bleSpamAlloc(_bleSpamCount)) { _bleSpamCount = 0; return; }
	for (int i = 0; i < _bleSpamCount; i++) {
		_bleSpamCopyName(_bleSpamNameAt(i), lines[i].c_str());
	}
	BleSpam::begin();
}

// Load a single custom name and start the BLE stack.
static void bleSpamLoadCustom(const char* name) {
	bleSpamReset();
	_bleSpamCount = 1;
	if (!_bleSpamAlloc(_bleSpamCount)) { _bleSpamCount = 0; return; }
	_bleSpamCopyName(_bleSpamNameAt(0), name);
	BleSpam::begin();
}

// Draw the whole status frame onto the canvas and flush it to the display.
static void bleSpamDrawStatus(const char* title, uint32_t sentShown) {
	String lines[] = {
		title,
		"Names: " + String(_bleSpamCount),
		"sent " + String(sentShown)
	};
	centeredPrintRows(lines, 3, SMALL_TEXT, true);
	drawSpinner();
	canvas.pushSprite(0, getStatusBarHeight());
}

// Keep the spinner animating while BleSpam::advertise() is blocking for the
// air time of the current beacon.
static void bleSpamAirTick() {
	globalTimer = millis();
	drawSpinner();
	canvas.pushSprite(0, getStatusBarHeight());
}

// Shared per-frame body: air one beacon and draw the status. The list must
// already be populated by one of the bleSpamLoad* helpers.
static void bleSpamSend(const char* title) {
	if (_bleSpamCount == 0 || _bleSpamNames == nullptr) {
		centeredPrint(L->TXT_BT_FILE_ERROR, MEDIUM_TEXT);
		return;
	}

	// Draw the frame for the beacon about to go on air (sent+1) before starting
	// the blocking advertisement, so the counter and spinner stay live during
	// the whole 250 ms air time.
	bleSpamDrawStatus(title, _bleSpamSent + 1);

	bool aired = BleSpam::advertise(_bleSpamNameAt(_bleSpamIndex), BLE_SPAM_AIR_MS, bleSpamAirTick);
	_bleSpamIndex++;
	if (_bleSpamIndex >= _bleSpamCount) _bleSpamIndex = 0;
	if (aired) {
		_bleSpamSent++;
	} else {
		// Start failed; restore the real counter value on screen.
		bleSpamDrawStatus(title, _bleSpamSent);
	}
}
