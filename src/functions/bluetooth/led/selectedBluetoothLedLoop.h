// PID::BT_LED_SELECTED
//
// Connects to the strip chosen in PID::BT_LED_SCAN and shows the control menu
// with inline controls (power, brightness, effect, speed) and the separate
// RGB picker process (PID::BT_LED_COLOR).

#include "ledPowerControl.h"
#include "ledBrightnessControl.h"
#include "ledEffectControl.h"
#include "ledSpeedControl.h"

static bool ledConnecting = false;
static uint8_t ledConnectError = 0;

void selectedBluetoothLedLoop() {
	bool setup = isSetup();

	// Entered from the scanned list (PID::BT_LED_SCAN): read the selected row
	// from cursor and start a non-blocking connection attempt.
	if (setup && previousProcess == PID::BT_LED_SCAN) {
		int idx = cursor - 2;
		if (idx < 0 || idx >= ledDeviceCount) {
			changeProcess(PID::BT_LED_SCAN);
			return;
		}
		ledSelectedIndex = idx;
		Serial.printf("[led] selected %d: addr=%s type=%u\n",
			idx, ledDevAddr[idx].c_str(), (unsigned)ledDevType[idx]);
		BleLed::startConnect(ledDevAddr[idx], ledDevType[idx]);
		ledConnecting = true;
		centeredPrint(L->TXT_CONNECTING, MEDIUM_TEXT);
		return;
	}

	if (ledConnecting) {
		BleLed::ConnectStatus status = BleLed::pollConnect();
		if (status == BleLed::CONNECT_PENDING) {
			if (isBtnBWasPressed() || isKbEscPressed()) {
				Serial.println("[led] connect cancel requested");
				BleLed::cancelConnect();
				ledConnecting = false;
				changeProcess(PID::BT_LED_SCAN);
				return;
			}
			centeredPrint(L->TXT_CONNECTING, MEDIUM_TEXT, true);
			drawSpinner();
			canvas.pushSprite(0, getStatusBarHeight());
			return;
		}
		ledConnecting = false;

		if (status == BleLed::CONNECT_OK) {
			cursor = 0;
			if (ledSelectedIndex >= 0 && ledSelectedIndex < ledDeviceCount) {
				uint8_t used = BleLed::connectedAddressType();
				if (ledDevType[ledSelectedIndex] != used) {
					Serial.printf("[led] device %d address type %u -> %u\n",
						ledSelectedIndex, (unsigned)ledDevType[ledSelectedIndex],
						(unsigned)used);
					ledDevType[ledSelectedIndex] = used;
				}
			}
			ledPowerReset();
			ledBrightnessReset();
			ledColorPickerReset();
			ledEffectReset();
			ledSpeedReset();
			// Re-enter so the control menu is drawn through the normal setup path.
			changeProcess(PID::BT_LED_SELECTED);
			return;
		}

		if (status == BleLed::CONNECT_CANCELLED) {
			changeProcess(PID::BT_LED_SCAN);
			return;
		}

		ledConnectError = (uint8_t)status;
		const char* reason = "ble init";
		if (ledConnectError == BleLed::SERVICE_NOT_FOUND) reason = "no FFF0/FFE0 service";
		else if (ledConnectError == BleLed::CHAR_NOT_FOUND) reason = "no write char";
		else if (ledConnectError == BleLed::CONNECT_FAILED) reason = "connect failed";
		Serial.printf("[led] FAILED: %s, heap=%u max=%u\n", reason,
			(unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
		String lines[] = { L->TXT_FAILED, reason };
		centeredPrintRows(lines, 2, MEDIUM_TEXT);
		delay(1800);
		changeProcess(PID::BT_LED_SCAN);
		return;
	}

	if (!BleLed::isConnected()) {
		menuCancelEdit();
		centeredPrint(L->TXT_DISCONNECTED, MEDIUM_TEXT);
		if (isBtnAWasPressed() || isBtnBWasPressed() || isKbEscPressed() || isKbEnterPressed()) {
			BleLed::disconnect();
			changeProcess(PID::BT_LED_SCAN);
		}
		return;
	}

	MENU ledControlMenu[] = {
		{PID::BT_LED_SCAN, L->MENU_BACK,                Icons::back},
		{PID::PLACEHOLDER, L->MENU_BT_LED_POWER,        Icons::bulb,            &ledPowerControl},
		{PID::PLACEHOLDER, L->MENU_SETTINGS_BRIGHTNESS, Icons::bulb,            &ledBrightnessControl},
		{PID::BT_LED_COLOR, L->MENU_SETTINGS_COLORS,    Icons::personalization},
		{PID::PLACEHOLDER, L->MENU_BT_LED_EFFECT,       Icons::bulb,            &ledEffectControl},
		{PID::PLACEHOLDER, L->MENU_BT_LED_SPEED,        Icons::clock,           &ledSpeedControl},
	};
	int ledControlMenuSize = sizeof(ledControlMenu) / sizeof(MENU);

	if (setup) {
		drawMenu(ledControlMenu, ledControlMenuSize);
	}
	menuLoop(ledControlMenu, ledControlMenuSize);
}
