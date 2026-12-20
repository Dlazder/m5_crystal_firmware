#include "bleLed.h"
#include <BLEUUID.h>

// Internal Bluedroid helper used to cancel a still-pending GATTC open. The
// public esp_ble_gattc_close() cannot cancel before a conn_id exists.
extern "C" void BTA_GATTC_CancelOpen(uint8_t client_if, uint8_t* remote_bda, uint8_t is_direct);

namespace BleLed {

bool connected = false;

namespace {

const uint16_t LED_APP_ID = 0x4C45;
const uint16_t LED_SERVICE_FFF0 = 0xFFF0;
const uint16_t LED_CHAR_FFF3 = 0xFFF3;
const uint16_t LED_SERVICE_FFE0 = 0xFFE0;
const uint16_t LED_CHAR_FFE1 = 0xFFE1;
const int MAX_SERVICES = 24;

enum Phase : uint8_t {
	PH_IDLE = 0,
	PH_REGISTERING,
	PH_OPENING,
	PH_RETRY_DELAY,
	PH_SETTLE,
	PH_SEARCHING,
	PH_CONNECTED,
};

struct ServiceEntry {
	esp_bt_uuid_t uuid;
	uint16_t start;
	uint16_t end;
};

volatile Phase phase = PH_IDLE;
volatile ConnectStatus lastResult = CONNECT_FAILED;

esp_gatt_if_t gattcIf = ESP_GATT_IF_NONE;
uint16_t connId = 0;
volatile bool connIdValid = false;
uint8_t usedAddressType = 0;

uint8_t remoteBda[6];
uint8_t firstType = 0;
uint8_t secondType = 0;
int attempt = 0;
uint8_t currentType = 0;

uint16_t writeHandle = 0;
esp_gatt_write_type_t writeType = ESP_GATT_WRITE_TYPE_RSP;

// Registration state (the GATTC app stays registered across reconnects).
volatile bool regPending = false;
volatile bool regDone = false;
volatile esp_gatt_status_t regStatus = ESP_GATT_ERROR;
bool gattcHandlerInstalled = false;

// Per-attempt event state written by the Bluedroid callback and read by poll.
volatile bool openDone = false;
volatile esp_gatt_status_t openStatus = ESP_GATT_ERROR;
volatile uint16_t openConnId = 0;
volatile bool linkLost = false;
volatile bool searchDone = false;
volatile esp_gatt_status_t searchStatus = ESP_GATT_ERROR;
volatile uint8_t serviceCount = 0;
ServiceEntry services[MAX_SERVICES];

// Timing for the post-link settle delay and alternate-address retry delay.
uint32_t settleStart = 0;
uint32_t retryAt = 0;

// Used by disconnect() to wait for the physical link-down event.
volatile bool waitingDisconnect = false;
volatile uint16_t waitingDisconnectId = 0;
volatile bool disconnectedSeen = false;

bool uuidEquals(const esp_bt_uuid_t& uuid, uint16_t shortUuid) {
	if (uuid.len == ESP_UUID_LEN_16) return uuid.uuid.uuid16 == shortUuid;
	if (uuid.len == ESP_UUID_LEN_32) return uuid.uuid.uuid32 == shortUuid;
	return BLEUUID(uuid).equals(BLEUUID(shortUuid));
}

bool charWritable(uint8_t props) {
	return (props & (ESP_GATT_CHAR_PROP_BIT_WRITE | ESP_GATT_CHAR_PROP_BIT_WRITE_NR)) != 0;
}

void gattcEventHandler(esp_gattc_cb_event_t event, esp_gatt_if_t iface, esp_ble_gattc_cb_param_t* param) {
	if (event == ESP_GATTC_REG_EVT) {
		if (param->reg.app_id == LED_APP_ID) {
			regStatus = param->reg.status;
			if (param->reg.status == ESP_GATT_OK) gattcIf = iface;
			regPending = false;
			regDone = true;
		}
		return;
	}

	if (gattcIf == ESP_GATT_IF_NONE || iface != gattcIf) return;

	switch (event) {
		case ESP_GATTC_OPEN_EVT: {
			// A late open from a cancelled attempt: drop it so it does not
			// linger and interfere with scanning or the next connection.
			if (phase != PH_OPENING ||
				memcmp(param->open.remote_bda, remoteBda, sizeof(remoteBda)) != 0) {
				if (param->open.status == ESP_GATT_OK && phase != PH_CONNECTED) {
					Serial.printf("[led] closing stale link conn_id=%u\n",
						(unsigned)param->open.conn_id);
					esp_ble_gattc_close(iface, param->open.conn_id);
				}
				return;
			}
			openConnId = param->open.conn_id;
			openStatus = param->open.status;
			openDone = true;
			break;
		}
		case ESP_GATTC_DISCONNECT_EVT: {
			uint16_t id = param->disconnect.conn_id;
			if (waitingDisconnect && id == waitingDisconnectId) {
				disconnectedSeen = true;
				waitingDisconnect = false;
			}
			if ((connIdValid && id == connId) ||
				(openDone && openStatus == ESP_GATT_OK && id == openConnId)) {
				linkLost = true;
				connected = false;
				if (phase == PH_CONNECTED) {
					phase = PH_IDLE;
					writeHandle = 0;
					connIdValid = false;
				}
			}
			break;
		}
		case ESP_GATTC_SEARCH_RES_EVT: {
			if (phase != PH_SEARCHING || param->search_res.conn_id != connId) break;
			uint8_t idx = serviceCount;
			if (idx < MAX_SERVICES) {
				services[idx].uuid = param->search_res.srvc_id.uuid;
				services[idx].start = param->search_res.start_handle;
				services[idx].end = param->search_res.end_handle;
				serviceCount = idx + 1;
			}
			break;
		}
		case ESP_GATTC_SEARCH_CMPL_EVT: {
			if (phase != PH_SEARCHING || param->search_cmpl.conn_id != connId) break;
			searchStatus = param->search_cmpl.status;
			searchDone = true;
			break;
		}
		default:
			break;
	}
}

// One link attempt with the next address type. On success leaves the link up
// and the write characteristic resolved.
void startOpenAttempt() {
	currentType = (attempt == 0) ? firstType : secondType;
	openDone = false;
	openStatus = ESP_GATT_ERROR;
	openConnId = 0;
	linkLost = false;
	connIdValid = false;
	connected = false;
	writeHandle = 0;
	phase = PH_OPENING;

	Serial.printf("[led] connect %s type=%d heap=%u\n",
		BLEAddress(remoteBda).toString().c_str(), (int)currentType,
		(unsigned)ESP.getFreeHeap());

	esp_err_t err = esp_ble_gattc_open(gattcIf, remoteBda,
		(esp_ble_addr_type_t)currentType, true);
	if (err != ESP_OK) {
		Serial.printf("[led] esp_ble_gattc_open failed: %d\n", (int)err);
		linkLost = true;
		openDone = true;
		openStatus = ESP_GATT_ERROR;
	}
}

void handleLinkFailure() {
	connected = false;
	writeHandle = 0;
	phase = PH_IDLE;

	if (connIdValid && gattcIf != ESP_GATT_IF_NONE && !linkLost) {
		esp_ble_gattc_close(gattcIf, connId);
	}
	connIdValid = false;

	if (attempt == 0 && secondType != firstType) {
		attempt = 1;
		Serial.println("[led] retrying with alternate address type");
		phase = PH_RETRY_DELAY;
		retryAt = millis() + 300;
		lastResult = CONNECT_PENDING;
	} else {
		lastResult = CONNECT_FAILED;
	}
}

// Logs every service/characteristic and resolves the LED write characteristic.
ConnectStatus resolveWriteChar() {
	Serial.printf("[led] services: %u\n", (unsigned)serviceCount);

	bool haveFff0 = false;
	bool haveFfe0 = false;
	uint16_t fff0PrefHandle = 0;
	uint8_t fff0PrefProps = 0;
	uint16_t fff0AnyHandle = 0;
	uint8_t fff0AnyProps = 0;
	uint16_t ffe0PrefHandle = 0;
	uint8_t ffe0PrefProps = 0;
	uint16_t ffe0AnyHandle = 0;
	uint8_t ffe0AnyProps = 0;

	for (uint8_t s = 0; s < serviceCount; s++) {
		ServiceEntry& svc = services[s];
		bool isFff0 = uuidEquals(svc.uuid, LED_SERVICE_FFF0);
		bool isFfe0 = uuidEquals(svc.uuid, LED_SERVICE_FFE0);
		if (isFff0) haveFff0 = true;
		if (isFfe0) haveFfe0 = true;
		Serial.printf("[led]   service %s\n", BLEUUID(svc.uuid).toString().c_str());

		const int CHUNK = 8;
		esp_gattc_char_elem_t chars[CHUNK];
		uint16_t offset = 0;
		while (offset < 128) {
			uint16_t count = CHUNK;
			esp_gatt_status_t st = esp_ble_gattc_get_all_char(
				gattcIf, connId, svc.start, svc.end, chars, &count, offset);
			if (st != ESP_GATT_OK || count == 0 || offset >= count) break;
			uint16_t filled = count - offset;
			if (filled > CHUNK) filled = CHUNK;

			for (uint16_t i = 0; i < filled; i++) {
				esp_gattc_char_elem_t& ch = chars[i];
				bool wr = charWritable(ch.properties);
				bool nr = (ch.properties & ESP_GATT_CHAR_PROP_BIT_WRITE_NR) != 0;
				bool wrRsp = (ch.properties & ESP_GATT_CHAR_PROP_BIT_WRITE) != 0;
				Serial.printf("[led]     char %s write=%d writeNR=%d\n",
					BLEUUID(ch.uuid).toString().c_str(), wrRsp, nr);
				if (!wr) continue;
				if (isFff0) {
					if (uuidEquals(ch.uuid, LED_CHAR_FFF3)) {
						fff0PrefHandle = ch.char_handle;
						fff0PrefProps = ch.properties;
					} else if (fff0AnyHandle == 0) {
						fff0AnyHandle = ch.char_handle;
						fff0AnyProps = ch.properties;
					}
				} else if (isFfe0) {
					if (uuidEquals(ch.uuid, LED_CHAR_FFE1)) {
						ffe0PrefHandle = ch.char_handle;
						ffe0PrefProps = ch.properties;
					} else if (ffe0AnyHandle == 0) {
						ffe0AnyHandle = ch.char_handle;
						ffe0AnyProps = ch.properties;
					}
				}
			}
			offset += filled;
		}
	}

	uint16_t chosen = 0;
	uint8_t chosenProps = 0;
	if (fff0PrefHandle != 0) {
		chosen = fff0PrefHandle;
		chosenProps = fff0PrefProps;
	} else if (fff0AnyHandle != 0) {
		chosen = fff0AnyHandle;
		chosenProps = fff0AnyProps;
	} else if (ffe0PrefHandle != 0) {
		chosen = ffe0PrefHandle;
		chosenProps = ffe0PrefProps;
	} else if (ffe0AnyHandle != 0) {
		chosen = ffe0AnyHandle;
		chosenProps = ffe0AnyProps;
	}

	if (chosen == 0) {
		bool haveLedService = haveFff0 || haveFfe0;
		Serial.printf("[led] %s\n", haveLedService
			? "LED service found but no writable characteristic"
			: "neither FFF0 nor FFE0 service found");
		return haveLedService ? CHAR_NOT_FOUND : SERVICE_NOT_FOUND;
	}

	writeHandle = chosen;
	writeType = (chosenProps & ESP_GATT_CHAR_PROP_BIT_WRITE_NR)
		? ESP_GATT_WRITE_TYPE_NO_RSP : ESP_GATT_WRITE_TYPE_RSP;
	usedAddressType = currentType;
	Serial.printf("[led] write characteristic handle=%u (addrType=%u)\n",
		(unsigned)writeHandle, (unsigned)usedAddressType);
	return CONNECT_OK;
}

} // namespace

uint8_t connectedAddressType() {
	return usedAddressType;
}

void startConnect(const String& address, uint8_t addressType) {
	disconnect();

	connected = false;
	writeHandle = 0;
	writeType = ESP_GATT_WRITE_TYPE_RSP;
	connId = 0;
	connIdValid = false;
	linkLost = false;
	openDone = false;
	searchDone = false;
	serviceCount = 0;

	BLEAddress addr(std::string(address.c_str()));
	memcpy(remoteBda, *addr.getNative(), sizeof(remoteBda));

	firstType = addressType;
	secondType = (firstType == BLE_ADDR_TYPE_PUBLIC)
		? BLE_ADDR_TYPE_RANDOM : BLE_ADDR_TYPE_PUBLIC;
	attempt = 0;
	lastResult = CONNECT_PENDING;

	if (!BLEDevice::getInitialized()) {
		BLEDevice::init("M5 Crystal LED");
	}
	if (!gattcHandlerInstalled) {
		BLEDevice::setCustomGattcHandler(gattcEventHandler);
		gattcHandlerInstalled = true;
	}

	if (gattcIf == ESP_GATT_IF_NONE) {
		phase = PH_REGISTERING;
		if (!regPending) {
			regDone = false;
			regStatus = ESP_GATT_ERROR;
			regPending = true;
			Serial.printf("[led] gattc register heap=%u max=%u\n",
				(unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
			esp_err_t err = esp_ble_gattc_app_register(LED_APP_ID);
			if (err != ESP_OK) {
				Serial.printf("[led] app_register failed: %d\n", (int)err);
				regPending = false;
				lastResult = CONNECT_FAILED;
				phase = PH_IDLE;
			}
		}
	} else {
		startOpenAttempt();
	}
}

ConnectStatus pollConnect() {
	if (phase == PH_IDLE || phase == PH_CONNECTED) return lastResult;

	if (phase == PH_REGISTERING) {
		if (!regDone) return CONNECT_PENDING;
		if (regStatus != ESP_GATT_OK || gattcIf == ESP_GATT_IF_NONE) {
			Serial.printf("[led] gattc register failed: status=%d\n", (int)regStatus);
			lastResult = CONNECT_FAILED;
			phase = PH_IDLE;
			return lastResult;
		}
		startOpenAttempt();
		if (phase == PH_IDLE) return lastResult;
		return CONNECT_PENDING;
	}

	if (phase == PH_RETRY_DELAY) {
		if ((int32_t)(millis() - retryAt) < 0) return CONNECT_PENDING;
		startOpenAttempt();
		if (phase == PH_IDLE) return lastResult;
		return CONNECT_PENDING;
	}

	if (phase == PH_OPENING) {
		if (linkLost) {
			Serial.println("[led] link failed");
			handleLinkFailure();
			return lastResult;
		}
		if (!openDone) return CONNECT_PENDING;
		if (openStatus != ESP_GATT_OK) {
			Serial.printf("[led] link failed status=%d\n", (int)openStatus);
			handleLinkFailure();
			return lastResult;
		}
		connId = openConnId;
		connIdValid = true;
		Serial.printf("[led] linked conn_id=%u heap=%u\n",
			(unsigned)connId, (unsigned)ESP.getFreeHeap());
		// Give the controller a moment before GATT discovery, matching the
		// stock app's delay after connection.
		settleStart = millis();
		phase = PH_SETTLE;
		return CONNECT_PENDING;
	}

	if (phase == PH_SETTLE) {
		if (linkLost) {
			Serial.println("[led] link dropped before service discovery");
			handleLinkFailure();
			return lastResult;
		}
		if ((int32_t)(millis() - settleStart) < 300) return CONNECT_PENDING;

		serviceCount = 0;
		searchDone = false;
		searchStatus = ESP_GATT_ERROR;
		phase = PH_SEARCHING;
		esp_err_t err = esp_ble_gattc_search_service(gattcIf, connId, nullptr);
		if (err != ESP_OK) {
			Serial.printf("[led] search_service failed: %d\n", (int)err);
			handleLinkFailure();
			return lastResult;
		}
		return CONNECT_PENDING;
	}

	if (phase == PH_SEARCHING) {
		if (linkLost) {
			Serial.println("[led] link dropped during service discovery");
			handleLinkFailure();
			return lastResult;
		}
		if (!searchDone) return CONNECT_PENDING;
		if (searchStatus != ESP_GATT_OK) {
			Serial.printf("[led] search failed status=%d\n", (int)searchStatus);
			handleLinkFailure();
			return lastResult;
		}

		ConnectStatus status = resolveWriteChar();
		if (status == CONNECT_OK) {
			connected = true;
			lastResult = CONNECT_OK;
			phase = PH_CONNECTED;
			return lastResult;
		}

		// Linked, but not a usable LED strip: close the link and report why.
		lastResult = status;
		phase = PH_IDLE;
		if (connIdValid && !linkLost) esp_ble_gattc_close(gattcIf, connId);
		connIdValid = false;
		return lastResult;
	}

	return lastResult;
}

void cancelConnect() {
	if (phase == PH_CONNECTED) {
		disconnect();
		return;
	}

	Phase old = phase;
	if (old == PH_OPENING) {
		if (openDone && openStatus == ESP_GATT_OK) {
			// Link completed just before cancel was noticed.
			connId = openConnId;
			connIdValid = true;
			if (gattcIf != ESP_GATT_IF_NONE) esp_ble_gattc_close(gattcIf, connId);
		} else if (gattcIf != ESP_GATT_IF_NONE) {
			BTA_GATTC_CancelOpen(gattcIf, remoteBda, 1);
		}
	} else if ((old == PH_SETTLE || old == PH_SEARCHING) &&
		connIdValid && gattcIf != ESP_GATT_IF_NONE) {
		esp_ble_gattc_close(gattcIf, connId);
	}

	phase = PH_IDLE;
	connected = false;
	writeHandle = 0;
	connIdValid = false;
	linkLost = false;
	openDone = false;
	searchDone = false;
	lastResult = CONNECT_CANCELLED;
	if (old != PH_IDLE) Serial.println("[led] connect cancelled");
}

void disconnect() {
	if (phase == PH_OPENING) {
		if (openDone && openStatus == ESP_GATT_OK) {
			connId = openConnId;
			connIdValid = true;
		} else {
			if (gattcIf != ESP_GATT_IF_NONE) BTA_GATTC_CancelOpen(gattcIf, remoteBda, 1);
			phase = PH_IDLE;
			connected = false;
			writeHandle = 0;
			connIdValid = false;
			if (lastResult == CONNECT_PENDING) lastResult = CONNECT_CANCELLED;
			return;
		}
	}

	bool hadLink = connIdValid && gattcIf != ESP_GATT_IF_NONE &&
		(phase == PH_OPENING || phase == PH_SETTLE || phase == PH_SEARCHING || phase == PH_CONNECTED);
	uint16_t cid = connId;
	bool alreadyDown = linkLost;

	phase = PH_IDLE;
	connected = false;
	writeHandle = 0;
	connIdValid = false;
	linkLost = false;
	if (lastResult == CONNECT_PENDING) lastResult = CONNECT_CANCELLED;

	if (!hadLink || alreadyDown) return;

	disconnectedSeen = false;
	waitingDisconnectId = cid;
	waitingDisconnect = true;
	esp_err_t err = esp_ble_gattc_close(gattcIf, cid);
	if (err == ESP_OK) {
		uint32_t start = millis();
		while (!disconnectedSeen && millis() - start < 1500) delay(5);
	}
	waitingDisconnect = false;
	Serial.printf("[led] disconnect %s, heap=%u\n",
		disconnectedSeen ? "complete" : "timed out",
		(unsigned)ESP.getFreeHeap());
	if (!disconnectedSeen) {
		esp_ble_gap_disconnect(remoteBda);
	}
}

bool sendFrame(const uint8_t frame[9]) {
	if (!connected || writeHandle == 0 || !connIdValid ||
		gattcIf == ESP_GATT_IF_NONE) {
		connected = false;
		return false;
	}
	// Prefer write-without-response when the characteristic supports it; some
	// clones only implement write-with-response.
	esp_err_t err = esp_ble_gattc_write_char(
		gattcIf, connId, writeHandle, 9, const_cast<uint8_t*>(frame),
		writeType, ESP_GATT_AUTH_REQ_NONE);
	if (err != ESP_OK) {
		Serial.printf("[led] write failed: %d\n", (int)err);
		return false;
	}
	return true;
}

bool power(bool on) {
	uint8_t v = on ? 1 : 0;
	uint8_t frame[9] = { 0x7E, 0x04, 0x04, v, 0x00, v, 0xFF, 0x00, 0xEF };
	return sendFrame(frame);
}

bool brightness(uint8_t value) {
	if (value > 100) value = 100;
	uint8_t frame[9] = { 0x7E, 0x04, 0x01, value, 0xFF, 0xFF, 0xFF, 0x00, 0xEF };
	return sendFrame(frame);
}

bool color(uint8_t r, uint8_t g, uint8_t b) {
	uint8_t frame[9] = { 0x7E, 0x07, 0x05, 0x03, r, g, b, 0x10, 0xEF };
	return sendFrame(frame);
}

bool mode(uint8_t value) {
	uint8_t frame[9] = { 0x7E, 0x05, 0x03, (uint8_t)(value | 0x80), 0x03, 0xFF, 0xFF, 0x00, 0xEF };
	return sendFrame(frame);
}

bool speed(uint8_t value) {
	if (value > 100) value = 100;
	uint8_t frame[9] = { 0x7E, 0x04, 0x02, value, 0xFF, 0xFF, 0xFF, 0x00, 0xEF };
	return sendFrame(frame);
}

} // namespace BleLed
