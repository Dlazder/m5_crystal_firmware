// PID::NRF_JAMMER
//
// 2.4 GHz jammer built on the nRF24L01's constant-carrier (CONT_WAVE) TX mode.
// It hops through a set of channels — sequentially or in a shuffled (FHSS)
// order — while transmitting a full-power unmodulated carrier, polluting the
// selected part of the 2.4 GHz band. Channel sets and behaviour mirror Bruce's
// nrf_jammer module. Educational use only.

#include <esp_system.h> // esp_random()

void nrfJammerLoop() {
	static const uint32_t SAFETY_TIMEOUT_MS = 30000; // hard cutoff, like Bruce
	static const uint32_t HOP_INTERVAL_MS = 1;       // channel changes per loop tick
	static const uint32_t DRAW_INTERVAL_MS = 100;    // ~10 fps redraw

	// Channel sets (channel n = 2400 + n MHz). Arithmetic modes are generated
	// on the fly; the rest are spelled out because they aren't a simple range.
	static const uint8_t CH_TEST[] = {
		50, 52, 54, 56, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 78, 80,
		2,  4,  6,  8,  10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32,
		34, 36, 38, 40, 42, 44, 46, 48,
	};
	static const uint8_t CH_BLE_ADV_PRIORITY[] = { 37, 38, 39, 1, 2, 3, 25, 26, 27, 79, 80, 81 };
	static const uint8_t CH_ZIGBEE[] = {
		4,  5,  6,  9,  10, 11, 14, 15, 16, 19, 20, 21, 24, 25, 26,
		29, 30, 31, 34, 35, 36, 39, 40, 41, 44, 45, 46, 49, 50, 51,
		54, 55, 56, 59, 60, 61, 64, 65, 66, 69, 70, 71, 74, 75, 76,
		79, 80, 81,
	};

	struct JamMode {
		const char* name;
		const uint8_t* channels; // nullptr → arithmetic: start + step*i
		uint8_t count;
		uint8_t start;
		uint8_t step;
	};

	static const JamMode MODES[] = {
		{ "Test",        CH_TEST,            sizeof(CH_TEST) / sizeof(CH_TEST[0]), 0, 0 },
		{ "WiFi",        nullptr,            16, 2, 5 },   // 2,7,12,...,77
		{ "BLE",         nullptr,            40, 2, 1 },   // 2..41
		{ "BLE Adv Pri", CH_BLE_ADV_PRIORITY, sizeof(CH_BLE_ADV_PRIORITY) / sizeof(CH_BLE_ADV_PRIORITY[0]), 0, 0 },
		{ "Bluetooth",   nullptr,            79, 2, 1 },   // 2..80
		{ "USB",         nullptr,            20, 32, 2 },  // 32,34,...,70
		{ "Video Stream", nullptr,           33, 60, 2 },  // 60,62,...,124
		{ "RC",          nullptr,            20, 1, 2 },   // 1,3,...,39
		{ "Zigbee",      CH_ZIGBEE,          sizeof(CH_ZIGBEE) / sizeof(CH_ZIGBEE[0]), 0, 0 },
		{ "Full",        nullptr,            124, 1, 1 },  // 1..124
	};
	static const int MODE_COUNT = sizeof(MODES) / sizeof(MODES[0]);

	static bool available = false;
	static int modeIndex = 0;
	static int hopIndex = 0;
	static bool fhss = false; // false = sequential, true = shuffled (FHSS)
	static uint8_t shuffled[128];
	static bool needReshuffle = true;
	static uint8_t currentChannel = 0; // channel the radio is actually on
	static uint32_t jamStartMs = 0;
	static int hopTimer = 0;
	static int drawTimer = 0;
	static bool timedOut = false;

	// Resolve the n-th channel of a mode (handles both static and arithmetic sets).
	auto channelAt = [](int mode, int idx) -> uint8_t {
		const JamMode& m = MODES[mode];
		if (m.channels) return m.channels[idx];
		return m.start + (uint8_t)(m.step * idx);
	};

	auto resetHop = []() {
		hopIndex = 0;
		needReshuffle = true;
	};

	if (isSetup()) {
		available = nrfRadioOpen();
		if (available) {
			modeIndex = 0;
			fhss = false;
			resetHop();
			jamStartMs = millis();
			hopTimer = millis();
			drawTimer = millis();
			timedOut = false;
			currentChannel = channelAt(0, 0);
			NRF24::carrierBegin(currentChannel);
		}
	}

	if (!available) {
		String lines[] = {
			"NRF24 not found",
			"CSN" + String(NrfPins::csn) + " SCK" + String(NrfPins::sck) + " MOSI" + String(NrfPins::mosi),
			"MISO" + String(NrfPins::miso) + " CE" + String(NrfPins::ce),
		};
		centeredPrintRows(lines, 3, SMALL_TEXT);
		if (checkExit()) nrfRadioClose();
		return;
	}

	// Safety timeout: stop transmitting once, then show a notice.
	if (!timedOut && millis() - jamStartMs >= SAFETY_TIMEOUT_MS) {
		timedOut = true;
		NRF24::carrierEnd();
	}
	if (timedOut) {
		String lines[] = { "Safety timeout", "30s reached" };
		centeredPrintRows(lines, 2, SMALL_TEXT, true);
		drawHintCustom("esc: back", "B: back");
		canvas.pushSprite(0, getStatusBarHeight());
		if (checkExit()) nrfRadioClose();
		return;
	}

	// Hop channels (non-blocking).
	if (checkTimer(HOP_INTERVAL_MS, true, &hopTimer)) {
		hopIndex++;
		if (hopIndex >= (int)MODES[modeIndex].count) resetHop();

		int chIdx;
		if (fhss) {
			if (needReshuffle) {
				int cnt = MODES[modeIndex].count;
				for (int i = 0; i < cnt; i++) shuffled[i] = i;
				for (int i = cnt - 1; i > 0; i--) {
					int j = esp_random() % (i + 1);
					uint8_t t = shuffled[i];
					shuffled[i] = shuffled[j];
					shuffled[j] = t;
				}
				needReshuffle = false;
			}
			chIdx = shuffled[hopIndex];
		} else {
			chIdx = hopIndex;
		}
		currentChannel = channelAt(modeIndex, chIdx);
		NRF24::carrierSetChannel(currentChannel);
	}

	// Controls: change mode, toggle hop style, exit.
	if (isKbDownPressed()) { modeIndex = (modeIndex + 1) % MODE_COUNT; resetHop(); }
	if (isKbUpPressed() || isBtnPWRWasPressed()) { modeIndex = (modeIndex + MODE_COUNT - 1) % MODE_COUNT; resetHop(); }
	if (isBtnAWasPressed() || isKbEnterPressed()) {
		fhss = !fhss;
		resetHop();
		soundBeep();
	}

	// Draw (~10 fps).
	if (checkTimer(DRAW_INTERVAL_MS, true, &drawTimer)) {
		canvas.clear();
		canvas.setTextColor(FGCOLOR, BGCOLOR);

		canvas.setTextSize(SMALL_TEXT);
		canvas.setCursor(2, 2);
		canvas.print("NRF JAMMER");
		int titleH = canvas.fontHeight();

		uint32_t elapsed = millis() - jamStartMs;
		unsigned secs = elapsed / 1000;
		char line[32];

		canvas.setTextSize(TINY_TEXT);
		int fh = canvas.fontHeight();
		int y = 2 + titleH + 4;

		canvas.setCursor(2, y);
		canvas.print("MODE: ");
		canvas.print(MODES[modeIndex].name);
		y += fh;

		canvas.setCursor(2, y);
		canvas.print("HOP : ");
		canvas.print(fhss ? "FHSS" : "Sequential");
		y += fh;

		snprintf(line, sizeof(line), "CH  : %u (%u MHz)", (unsigned)currentChannel, (unsigned)(2400 + currentChannel));
		canvas.setCursor(2, y);
		canvas.print(line);
		y += fh;

		snprintf(line, sizeof(line), "TIME: %02u:%02u", secs / 60, secs % 60);
		canvas.setCursor(2, y);
		canvas.print(line);

		canvas.pushSprite(0, getStatusBarHeight());
	}

	drawHintCustom("up/down: mode  enter: hop  esc: exit", "PWR: mode  A: hop  B: exit");

	if (checkExit()) {
		NRF24::carrierEnd();
		nrfRadioClose();
	}
}
