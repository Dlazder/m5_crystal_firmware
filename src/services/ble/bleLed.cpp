#include "bleLed.h"

namespace BleLed {

bool connected = false;

static BLEClient* client = nullptr;
static BLERemoteCharacteristic* writeChar = nullptr;

static const char* SERVICE_FFF0 = "0000fff0-0000-1000-8000-00805f9b34fb";
static const char* CHAR_FFF3 = "0000fff3-0000-1000-8000-00805f9b34fb";
static const char* SERVICE_FFE0 = "0000ffe0-0000-1000-8000-00805f9b34fb";
static const char* CHAR_FFE1 = "0000ffe1-0000-1000-8000-00805f9b34fb";

void disconnect() {
	if (client != nullptr) {
		if (client->isConnected()) client->disconnect();
		delete client;
		client = nullptr;
	}
	writeChar = nullptr;
	connected = false;
}

bool connect(const String& address, uint8_t addressType) {
	disconnect();

	if (!BLEDevice::getInitialized()) {
		BLEDevice::init("M5 Crystal LED");
	}

	client = new BLEClient();
	BLEAddress addr(std::string(address.c_str()));
	if (!client->connect(addr, (esp_ble_addr_type_t)addressType)) {
		delete client;
		client = nullptr;
		connected = false;
		return false;
	}

	// Give the controller a moment before GATT discovery, matching the stock
	// app's delay after connection.
	delay(500);
	client->setMTU(63);

	BLERemoteService* service = client->getService(BLEUUID(SERVICE_FFF0));
	writeChar = service != nullptr ? service->getCharacteristic(BLEUUID(CHAR_FFF3)) : nullptr;

	if (writeChar == nullptr) {
		service = client->getService(BLEUUID(SERVICE_FFE0));
		writeChar = service != nullptr ? service->getCharacteristic(BLEUUID(CHAR_FFE1)) : nullptr;
	}

	if (writeChar == nullptr) {
		client->disconnect();
		delete client;
		client = nullptr;
		connected = false;
		return false;
	}

	connected = true;
	return true;
}

bool sendFrame(const uint8_t frame[9]) {
	if (!connected || writeChar == nullptr || client == nullptr || !client->isConnected()) {
		connected = false;
		return false;
	}
	// Prefer write-without-response when the characteristic supports it; some
	// clones only implement write-with-response.
	bool response = !writeChar->canWriteNoResponse();
	writeChar->writeValue(const_cast<uint8_t*>(frame), 9, response);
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
