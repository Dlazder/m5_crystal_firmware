#include "bleSpam.h"
#include "../storage/storage.h"
#include <BLEDevice.h>
#include <esp_bt.h>     // esp_ble_tx_power_set()
#include <esp_system.h> // esp_random()

namespace BleSpam {

uint32_t sent = 0;

namespace {

bool began = false;
bool advActive = false;

// Completion flags set from the GAP event callback (runs on Bluedroid's task)
// and polled from the caller. Each GAP command below is asynchronous, so these
// let us wait until the controller has actually applied it instead of blindly
// counting queued requests that might never hit the air.
const uint32_t EVT_TIMEOUT_MS = 100;
volatile bool rawDataDone = false;
volatile bool startDone = false;
volatile bool stopDone = false;
volatile esp_bt_status_t startStatus = ESP_BT_STATUS_FAIL;

void gapEventHandler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param) {
	switch (event) {
		case ESP_GAP_BLE_ADV_DATA_RAW_SET_COMPLETE_EVT:
			rawDataDone = true;
			break;
		case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
			startStatus = param->adv_start_cmpl.status;
			startDone = true;
			break;
		case ESP_GAP_BLE_ADV_STOP_COMPLETE_EVT:
			stopDone = true;
			break;
		default:
			break;
	}
}

bool waitFlag(volatile bool& flag, uint32_t timeoutMs) {
	uint32_t started = millis();
	while (!flag) {
		if (millis() - started >= timeoutMs) return false;
		delay(1);
	}
	return true;
}

// BLE advertising flag bits (AD type 0x01).
const uint8_t FLAG_GEN_DISC     = 0x02; // LE General Discoverable
const uint8_t FLAG_BREDR_NOT_SPT = 0x04; // BR/EDR Not Supported

// Build a raw advertising payload (max 31 bytes) advertising `name` as its
// Complete Local Name. Returns the payload length.
int buildPayload(uint8_t* raw, const char* name) {
	int n = strlen(name);
	if (n > 26) n = 26; // 31 - 3 (flags AD) - 2 (name AD header) = 26

	int pos = 0;
	// Flags AD
	raw[pos++] = 0x02; // length
	raw[pos++] = 0x01; // type: Flags
	raw[pos++] = FLAG_GEN_DISC | FLAG_BREDR_NOT_SPT;
	// Complete Local Name AD
	raw[pos++] = (uint8_t)(n + 1);
	raw[pos++] = 0x09; // type: Complete Local Name
	memcpy(raw + pos, name, n);
	pos += n;
	return pos;
}

void stopAdvertising() {
	if (!advActive) return;
	stopDone = false;
	if (esp_ble_gap_stop_advertising() == ESP_OK) {
		waitFlag(stopDone, EVT_TIMEOUT_MS);
	}
	advActive = false;
}

} // namespace

bool begin() {
	if (began) {
		BLEDevice::setCustomGapHandler(gapEventHandler);
		return true;
	}
	Storage::unmountSD();
	Storage::unmountLittleFS();
	BLEDevice::init("");
	began = BLEDevice::getInitialized();
	if (began) {
		// Chained on top of BLEDevice's own handler so other BLE features keep
		// working after we return to the menu.
		BLEDevice::setCustomGapHandler(gapEventHandler);
		// Use the highest BLE advertising TX power the chip supports so spoofed
		// devices are picked up at the same range as real nearby devices.
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C3)
		esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ESP_PWR_LVL_P21);
#else
		esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ESP_PWR_LVL_P9);
#endif
	}
	return began;
}

void stop() {
	if (!began) return;
	stopAdvertising();
	// Unhook so the rest of the firmware's BLE features see only BLEDevice's
	// own event handler again.
	BLEDevice::setCustomGapHandler(nullptr);
}

void randomMac(uint8_t mac[6]) {
	uint32_t a = esp_random();
	uint32_t b = esp_random();
	// Top two bits of byte 0 = 00 -> non-resolvable private address (NRPA).
	mac[0] = (uint8_t)(a & 0x3F);
	mac[1] = (uint8_t)(a >> 8);
	mac[2] = (uint8_t)(a >> 16);
	mac[3] = (uint8_t)(a >> 24);
	mac[4] = (uint8_t)b;
	mac[5] = (uint8_t)(b >> 8);
}

bool advertise(const char* name, uint32_t airMs, AirTickFn onAir) {
	if (!began) return false;

	// Make sure the previous advertising instance is fully stopped before
	// changing the address/data, otherwise the controller may ignore the new
	// random address or keep airing the previous payload.
	stopAdvertising();

	uint8_t mac[6];
	randomMac(mac);
	if (esp_ble_gap_set_rand_addr(mac) != ESP_OK) return false;

	uint8_t raw[31];
	int len = buildPayload(raw, name);
	rawDataDone = false;
	if (esp_ble_gap_config_adv_data_raw(raw, len) != ESP_OK) return false;
	// Bluedroid processes commands in FIFO order, so once the adv data is
	// confirmed set the preceding random address is already in the controller.
	if (!waitFlag(rawDataDone, EVT_TIMEOUT_MS)) return false;

	esp_ble_adv_params_t params = {};
	// Tight 20-25 ms interval: as many advertising events as possible within the
	// per-name air time, so scanners reliably see every spoofed device.
	params.adv_int_min       = 0x20;
	params.adv_int_max       = 0x28;
	params.adv_type          = ADV_TYPE_IND;
	params.own_addr_type     = BLE_ADDR_TYPE_RANDOM;
	params.channel_map       = ADV_CHNL_ALL;
	params.adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY;

	startDone = false;
	startStatus = ESP_BT_STATUS_FAIL;
	if (esp_ble_gap_start_advertising(&params) != ESP_OK) return false;
	if (!waitFlag(startDone, EVT_TIMEOUT_MS)) return false;
	if (startStatus != ESP_BT_STATUS_SUCCESS) return false;
	advActive = true;

	if (airMs) {
		uint32_t started = millis();
		uint32_t nextTick = started + 22;
		while (millis() - started < airMs) {
			if (onAir && (int32_t)(millis() - nextTick) >= 0) {
				onAir();
				nextTick += 22;
			}
			delay(2);
		}
	}

	stopAdvertising();
	// Count only beacons that were confirmed started (and thus actually aired)
	// and each count is one unique name+MAC beacon, not one radio packet.
	sent++;
	return true;
}

} // namespace BleSpam
