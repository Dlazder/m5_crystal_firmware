// PID::BT_LED_SELECTED
//
// Connects to the strip chosen in PID::BT_LED_SCAN and shows the control menu
// with inline controls (power, brightness, color, effect, speed). Each control
// lives in its own `led*Control.h` file next to this one.

#include "ledPowerControl.h"
#include "ledBrightnessControl.h"
#include "ledColorControl.h"
#include "ledEffectControl.h"
#include "ledSpeedControl.h"

static volatile int ledConnectState = 0; // 0 idle, 1 busy, 2 ok, 3 failed
static String ledSelectedAddr;
static uint8_t ledSelectedType = 0;

static void ledConnectTaskFunc(void* param) {
	bool ok = BleLed::connect(ledSelectedAddr, ledSelectedType);
	ledConnectState = ok ? 2 : 3;
	vTaskDelete(NULL);
}

void selectedBluetoothLedLoop() {
	bool setup = isSetup();

	// Entered from the scanned list (PID::BT_LED_SCAN): read the selected row
	// from cursor and start connecting in the background.
	if (setup && previousProcess == PID::BT_LED_SCAN) {
		int idx = cursor - 2;
		if (idx < 0 || idx >= ledDeviceCount) {
			changeProcess(PID::BT_LED_SCAN);
			return;
		}
		ledSelectedIndex = idx;
		ledSelectedAddr = ledDevAddr[idx];
		ledSelectedType = ledDevType[idx];
		ledConnectState = 1;
		BleLed::disconnect();
		centeredPrint(L->TXT_CONNECTING, MEDIUM_TEXT);
		if (xTaskCreate(ledConnectTaskFunc, "ledConn", 8192, NULL, 1, NULL) != pdPASS) {
			ledConnectState = 3;
		}
		return;
	}

	if (ledConnectState == 1) {
		centeredPrint(L->TXT_CONNECTING, MEDIUM_TEXT, true);
		drawSpinner();
		canvas.pushSprite(0, getStatusBarHeight());
		return;
	}
	if (ledConnectState == 2) {
		ledConnectState = 0;
		cursor = 0;
		ledPowerReset();
		ledBrightnessReset();
		ledColorReset();
		ledEffectReset();
		ledSpeedReset();
		soundSuccess();
		// Re-enter so the control menu is drawn through the normal setup path.
		changeProcess(PID::BT_LED_SELECTED);
		return;
	}
	if (ledConnectState == 3) {
		ledConnectState = 0;
		centeredPrint(L->TXT_FAILED, MEDIUM_TEXT);
		delay(800);
		soundError();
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
		{PID::PLACEHOLDER, L->MENU_SETTINGS_COLORS,     Icons::personalization, &ledColorControl},
		{PID::PLACEHOLDER, L->MENU_BT_LED_EFFECT,       Icons::bulb,            &ledEffectControl},
		{PID::PLACEHOLDER, L->MENU_BT_LED_SPEED,        Icons::clock,           &ledSpeedControl},
	};
	int ledControlMenuSize = sizeof(ledControlMenu) / sizeof(MENU);

	if (setup) {
		drawMenu(ledControlMenu, ledControlMenuSize);
	}
	menuLoop(ledControlMenu, ledControlMenuSize);
}
