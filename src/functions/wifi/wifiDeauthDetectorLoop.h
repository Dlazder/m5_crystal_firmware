// PID::WIFI_DEAUTH_DETECTOR

// Passive deauth/disassociation detector.
// Hops over channels 1-13 in promiscuous mode, looks for 802.11 management
// frames with subtype 0xC (deauthentication) or 0xA (disassociation), and
// shows/beeps when one is seen.

#include "esp_wifi.h"

#define DDT_CHANNEL_COUNT 13
#define DDT_HOP_MS 300
#define DDT_RING_SIZE 32
#define DDT_ALERT_HOLD_MS 5000 // keep showing "attack" this long after the last frame
#define DDT_ALARM_INTERVAL_MS 1500
#define DDT_DRAW_MIN_MS 150 // coalesce redraws during a flood

struct DdtHit {
	uint8_t subtype; // 0xA = disassoc, 0xC = deauth
	uint8_t channel;
	int8_t rssi;
};

// Ring buffer: callback (WiFi task) -> main loop.
static DdtHit _ddtRing[DDT_RING_SIZE];
static volatile int _ddtHead = 0;
static volatile int _ddtTail = 0;
static volatile uint32_t _ddtTotal = 0;

static uint8_t _ddtChannel = 1;
static uint32_t _ddtHopAt = 0;
static uint32_t _ddtLastHit = 0;
static uint8_t _ddtLastSubtype = 0;
static uint8_t _ddtLastChannel = 1;
static int8_t _ddtLastRssi = 0;
static uint32_t _ddtLastAlarm = 0;
static uint32_t _ddtLastDraw = 0;
static bool _ddtActive = false;
static bool _ddtAlertShown = false;
static bool _ddtDirty = true;

static void _ddtSniffCb(void* buf, wifi_promiscuous_pkt_type_t type) {
	if (type != WIFI_PKT_MGMT) return;

	const wifi_promiscuous_pkt_t* pkt = (const wifi_promiscuous_pkt_t*)buf;
	if (pkt->rx_ctrl.sig_len < 24) return; // 802.11 header

	const uint8_t* frame = pkt->payload;
	uint16_t fc = frame[0] | (frame[1] << 8);
	if (((fc >> 2) & 0x3) != 0) return; // management frames only

	uint8_t subtype = (fc >> 4) & 0xF;
	if (subtype != 0xA && subtype != 0xC) return; // disassoc / deauth

	int next = (_ddtHead + 1) % DDT_RING_SIZE;
	if (next == _ddtTail) return;

	DdtHit& hit = _ddtRing[_ddtHead];
	hit.subtype = subtype;
	hit.channel = pkt->rx_ctrl.channel ? pkt->rx_ctrl.channel : _ddtChannel;
	hit.rssi = pkt->rx_ctrl.rssi;
	_ddtHead = next;
	_ddtTotal++;
}

static void _ddtNoteHit(const DdtHit& hit) {
	_ddtLastSubtype = hit.subtype;
	_ddtLastChannel = hit.channel;
	_ddtLastRssi = hit.rssi;
	_ddtLastHit = millis();
}

static void _ddtStart() {
	WiFi.mode(WIFI_STA);
	delay(50);

	_ddtHead = _ddtTail = 0;
	_ddtTotal = 0;
	_ddtLastHit = 0;
	_ddtLastSubtype = 0;
	_ddtLastChannel = 1;
	_ddtLastRssi = 0;
	_ddtLastAlarm = 0;
	_ddtLastDraw = 0;
	_ddtAlertShown = false;
	_ddtDirty = true;

	_ddtChannel = 1;
	esp_wifi_set_channel(_ddtChannel, WIFI_SECOND_CHAN_NONE);
	_ddtHopAt = millis() + DDT_HOP_MS;

	wifi_promiscuous_filter_t filter = {};
	filter.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;
	esp_wifi_set_promiscuous_filter(&filter);
	esp_wifi_set_promiscuous_rx_cb(&_ddtSniffCb);
	esp_wifi_set_promiscuous(true);
	_ddtActive = true;
}

static void _ddtStop() {
	if (!_ddtActive) return;
	esp_wifi_set_promiscuous(false);
	esp_wifi_set_promiscuous_rx_cb(nullptr);
	_ddtActive = false;
}

static void _ddtHop() {
	if (millis() < _ddtHopAt) return;
	_ddtChannel = _ddtChannel % DDT_CHANNEL_COUNT + 1;
	esp_wifi_set_channel(_ddtChannel, WIFI_SECOND_CHAN_NONE);
	_ddtHopAt = millis() + DDT_HOP_MS;
}

static const char* _ddtSubtypeStr(uint8_t subtype) {
	return subtype == 0xA ? "disassoc" : "deauth";
}

static void _ddtDraw() {
	bool alert = _ddtLastHit != 0 && (millis() - _ddtLastHit) < DDT_ALERT_HOLD_MS;

	String lines[3];
	lines[0] = alert ? _ddtSubtypeStr(_ddtLastSubtype) : "monitoring";
	lines[1] = String((uint32_t)_ddtTotal) + " frames";
	lines[2] = (_ddtTotal == 0)
		? "no hits yet"
		: "rssi " + String(_ddtLastRssi) + " dBm  ch " + String(_ddtLastChannel);

	centeredPrintRows(lines, 3, MEDIUM_TEXT);
}

void wifiDeauthDetectorLoop() {
	if (isSetup()) {
		_ddtStart();
	}

	bool gotHit = false;
	while (_ddtTail != _ddtHead) {
		DdtHit hit = _ddtRing[_ddtTail];
		_ddtTail = (_ddtTail + 1) % DDT_RING_SIZE;
		_ddtNoteHit(hit);
		gotHit = true;
	}

	_ddtHop();
	if (gotHit) _ddtDirty = true;

	if (checkExit()) {
		_ddtStop();
		canvas.fillSprite(BGCOLOR);
		canvas.pushSprite(0, getStatusBarHeight());
		return;
	}

	bool alert = _ddtLastHit != 0 && (millis() - _ddtLastHit) < DDT_ALERT_HOLD_MS;
	if (alert != _ddtAlertShown) {
		_ddtAlertShown = alert;
		_ddtDirty = true;
		if (alert) dimmerWake();
	}

	// Beep on new frames, throttled so one stray frame beeps once and a flood
	if (gotHit && (millis() - _ddtLastAlarm) >= DDT_ALARM_INTERVAL_MS) {
		_ddtLastAlarm = millis();
		soundBeep();
	}

	if (!_ddtDirty) return;
	uint32_t now = millis();
	if (_ddtLastDraw != 0 && (now - _ddtLastDraw) < DDT_DRAW_MIN_MS) return;
	_ddtDirty = false;
	_ddtLastDraw = now;
	_ddtDraw();
}
