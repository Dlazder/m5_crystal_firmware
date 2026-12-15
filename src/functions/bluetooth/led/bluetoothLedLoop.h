// PID::BT_LED
//
// BLE LED strip controller for strips driven by the Android "Lotus Lantern"
// app (ELK-BLEDOM / MELK / XSL / LED LIGHT STRIP family).
//
// Flow: background scan -> list of compatible strips -> connect (background
// task) -> standard control submenu. Each parameter (power, brightness, color,
// effect, speed) is handled by its own PID (BT_LED_*).

#include <esp_wifi.h>

enum {
	LED_PHASE_SCAN = 0,
	LED_PHASE_LIST,
	LED_PHASE_CONNECT,
	LED_PHASE_CONTROL,
};

static int ledPhase = LED_PHASE_SCAN;
static MENU* ledMenu = nullptr;
static int ledDeviceCount = 0;
static const int LED_MAX_DEVICES = 32;
static String ledDevAddr[LED_MAX_DEVICES];
static uint8_t ledDevType[LED_MAX_DEVICES];

static volatile bool ledScanRunning = false;
static volatile bool ledScanDone = false;
static volatile bool ledWifiPaused = false;
static TaskHandle_t ledScanTask = NULL;

static volatile int ledConnectState = 0; // 0 idle, 1 busy, 2 ok, 3 failed
static String ledSelectedAddr;
static uint8_t ledSelectedType = 0;

// Parameter state shared with the BT_LED_* screens.
static bool ledPowerOn = false;
static int ledBrightness = 100;
static int ledColorIndex = 0;
static int ledMode = 1;
static int ledSpeed = 50;

static const char* const LED_NAME_PREFIXES[] = {
	"ELK-", "ELK~", "MELK-", "XSL-", "LED LIGHT STRIP",
	"BLEDDM", "BLEDOB", "LEDBLE", "LEDDMX", "LEDSMART",
	"LEDSUN", "LEDLIKE", "LEDPHO",
};

static const uint8_t LED_COLORS[][3] = {
	{ 255,   0,   0 }, // red
	{   0, 255,   0 }, // green
	{   0,   0, 255 }, // blue
	{ 255, 255, 255 }, // white
	{ 255, 160,  60 }, // warm
	{   0, 255, 255 }, // cyan
	{ 255,   0, 255 }, // magenta
	{ 255, 255,   0 }, // yellow
};
static const uint16_t LED_COLOR_SWATCHES[] = {
	TFT_RED, TFT_GREEN, TFT_BLUE, TFT_WHITE,
	TFT_ORANGE, TFT_CYAN, TFT_MAGENTA, TFT_YELLOW,
};
static const char* const LED_COLOR_NAMES[] = {
	"RED", "GREEN", "BLUE", "WHITE", "WARM", "CYAN", "MAGENTA", "YELLOW",
};
static const int LED_COLOR_COUNT = sizeof(LED_COLORS) / sizeof(LED_COLORS[0]);
static const int LED_MODE_MAX = 13;

static bool ledIsParameterProcess(int pid) {
	return pid == PID::BT_LED_POWER || pid == PID::BT_LED_BRIGHTNESS ||
		pid == PID::BT_LED_COLOR || pid == PID::BT_LED_EFFECT || pid == PID::BT_LED_SPEED;
}

static bool ledIsCandidate(BLEAdvertisedDevice& device) {
	String up = device.getName().c_str();
	up.toUpperCase();
	for (size_t i = 0; i < sizeof(LED_NAME_PREFIXES) / sizeof(LED_NAME_PREFIXES[0]); i++) {
		if (up.startsWith(LED_NAME_PREFIXES[i])) return true;
	}
	if (device.haveServiceUUID()) {
		int n = device.getServiceUUIDCount();
		for (int i = 0; i < n; i++) {
			String u = device.getServiceUUID(i).toString().c_str();
			u.toLowerCase();
			if (u.indexOf("fff0") >= 0 || u.indexOf("ffe0") >= 0) return true;
		}
	}
	return false;
}

static void ledScanTaskFunc(void* param) {
	esp_wifi_stop();
	ledWifiPaused = true;
	delay(20);

	BLEDevice::init("");
	BLEScan* scan = BLEDevice::getScan();
	scan->setActiveScan(true);
	scan->setInterval(100);
	scan->setWindow(99);
	scan->clearResults();
	scan->start(6, false);

	if (ledWifiPaused) {
		esp_wifi_start();
		ledWifiPaused = false;
	}
	ledScanDone = true;
	vTaskDelete(NULL);
}

static void ledStartScan() {
	ledPhase = LED_PHASE_SCAN;
	ledDeviceCount = 0;
	if (!ledScanRunning) {
		ledScanDone = false;
		ledScanRunning = true;
		if (xTaskCreate(ledScanTaskFunc, "ledScan", 6144, NULL, 1, &ledScanTask) != pdPASS) {
			ledScanRunning = false;
		}
	}
}

static void ledBuildMenu() {
	ledScanRunning = false;

	BLEScanResults results = BLEDevice::getScan()->getResults();
	int total = results.getCount();

	delete[] ledMenu;
	MENU* menu = new MENU[LED_MAX_DEVICES + 2];
	menu[0] = { PID::BLUETOOTH, L->MENU_BACK, Icons::back, nullptr };
	menu[1] = { PID::BT_LED, L->MENU_RESCAN, Icons::find, nullptr };

	int count = 0;
	for (int i = 0; i < total && count < LED_MAX_DEVICES; i++) {
		BLEAdvertisedDevice device = results.getDevice(i);
		if (!ledIsCandidate(device)) continue;

		String devName = device.getName().c_str();
		String name = (device.haveName() && devName.length() > 0)
			? devName.substring(0, 14)
			: String(device.getAddress().toString().c_str());

		menu[2 + count] = { PID::BT_LED, name, nullptr, nullptr };
		ledDevAddr[count] = device.getAddress().toString().c_str();
		ledDevType[count] = (uint8_t)device.getAddressType();
		count++;
	}

	ledMenu = menu;
	ledDeviceCount = count;
	cursor = 0;
	ledPhase = LED_PHASE_LIST;
	drawMenu(ledMenu, ledDeviceCount + 2);
}

static void ledConnectTaskFunc(void* param) {
	bool ok = BleLed::connect(ledSelectedAddr, ledSelectedType);
	ledConnectState = ok ? 2 : 3;
	vTaskDelete(NULL);
}

void bluetoothLedLoop() {
	bool setup = isSetup();
	if (setup) {
		if (previousProcess == PID::BT_LED && ledPhase == LED_PHASE_LIST) {
			if (cursor == 1) {
				// Rescan
				ledStartScan();
				return;
			}
			if (cursor >= 2 && cursor - 2 < ledDeviceCount) {
				int idx = cursor - 2;
				ledSelectedAddr = ledDevAddr[idx];
				ledSelectedType = ledDevType[idx];
				ledPhase = LED_PHASE_CONNECT;
				ledConnectState = 1;
				centeredPrint(L->TXT_CONNECTING, MEDIUM_TEXT);
				if (xTaskCreate(ledConnectTaskFunc, "ledConn", 8192, NULL, 1, NULL) != pdPASS) {
					ledConnectState = 3;
				}
				return;
			}
		} else if (!ledIsParameterProcess(previousProcess) && previousProcess != PID::BT_LED) {
			// Fresh entry from the Bluetooth menu.
			BleLed::disconnect();
			delete[] ledMenu;
			ledMenu = nullptr;
			ledDeviceCount = 0;
			ledStartScan();
			return;
		}
	}

	if (ledPhase == LED_PHASE_SCAN) {
		if (ledScanRunning && ledScanDone) {
			ledBuildMenu();
		} else if (ledScanRunning) {
			centeredPrint(L->TXT_SCANNING, MEDIUM_TEXT, true);
			drawSpinner();
			canvas.pushSprite(0, getStatusBarHeight());
			checkExit(PID::BLUETOOTH);
			return;
		}

		// If the scan finished while we were away, fall through to the list.
		if (ledPhase == LED_PHASE_SCAN && ledMenu == nullptr) {
			ledStartScan();
			return;
		}
	}

	if (ledPhase == LED_PHASE_LIST) {
		if (ledMenu != nullptr) {
			menuLoop(ledMenu, ledDeviceCount + 2);
		} else {
			ledStartScan();
		}
		return;
	}

	if (ledPhase == LED_PHASE_CONNECT) {
		if (ledConnectState == 1) {
			centeredPrint(L->TXT_CONNECTING, MEDIUM_TEXT, true);
			drawSpinner();
			canvas.pushSprite(0, getStatusBarHeight());
			return;
		}
		if (ledConnectState == 2) {
			ledConnectState = 0;
			cursor = 0;
			ledPowerOn = false;
			ledBrightness = 100;
			ledColorIndex = 0;
			ledMode = 1;
			ledSpeed = 50;
			ledPhase = LED_PHASE_CONTROL;
			soundSuccess();
			// Re-enter so the control menu is drawn through the normal setup path.
			changeProcess(PID::BT_LED);
			return;
		}
		if (ledConnectState == 3) {
			ledConnectState = 0;
			centeredPrint(L->TXT_FAILED, MEDIUM_TEXT);
			delay(800);
			soundError();
			ledPhase = LED_PHASE_LIST;
			if (ledMenu != nullptr) drawMenu(ledMenu, ledDeviceCount + 2);
			return;
		}
		return;
	}

	if (ledPhase == LED_PHASE_CONTROL) {
		if (!BleLed::isConnected()) {
			centeredPrint(L->TXT_DISCONNECTED, MEDIUM_TEXT);
			if (isBtnAWasPressed() || isBtnBWasPressed() || isKbEscPressed() || isKbEnterPressed()) {
				BleLed::disconnect();
				changeProcess(PID::BLUETOOTH);
			}
			return;
		}

		MENU ledControlMenu[] = {
			{PID::BLUETOOTH,         L->MENU_BACK, Icons::back},
			{PID::BT_LED_POWER,      L->MENU_BT_LED_POWER, Icons::flashlight},
			{PID::BT_LED_BRIGHTNESS, L->MENU_SETTINGS_BRIGHTNESS, Icons::personalization},
			{PID::BT_LED_COLOR,      L->MENU_SETTINGS_COLORS, Icons::personalization},
			{PID::BT_LED_EFFECT,     L->MENU_BT_LED_EFFECT, Icons::flashlight},
			{PID::BT_LED_SPEED,      L->MENU_BT_LED_SPEED, Icons::clock},
		};
		int ledControlMenuSize = sizeof(ledControlMenu) / sizeof(MENU);

		if (setup) {
			drawMenu(ledControlMenu, ledControlMenuSize);
		}
		menuLoop(ledControlMenu, ledControlMenuSize);
		return;
	}
}
