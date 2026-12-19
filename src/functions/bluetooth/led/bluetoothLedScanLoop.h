// PID::BT_LED_SCAN

#include <esp_wifi.h>

enum {
	LED_SCAN_PHASE_SCAN = 0,
	LED_SCAN_PHASE_LIST,
};

static int ledScanPhase = LED_SCAN_PHASE_SCAN;
static MENU* ledScanMenu = nullptr;
static int ledDeviceCount = 0;
static const int LED_MAX_DEVICES = 32;
static String ledDevAddr[LED_MAX_DEVICES];
static uint8_t ledDevType[LED_MAX_DEVICES];
static int ledSelectedIndex = -1; // index into the list chosen for control

static volatile bool ledScanRunning = false;
static volatile bool ledScanDone = false;
static volatile bool ledWifiPaused = false;
static TaskHandle_t ledScanTask = NULL;

static const char* const LED_NAME_PREFIXES[] = {
	"ELK-", "ELK~", "MELK-", "XSL-", "LED LIGHT STRIP",
	"BLEDDM", "BLEDOB", "LEDBLE", "LEDDMX", "LEDSMART",
	"LEDSUN", "LEDLIKE", "LEDPHO",
};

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
	ledScanPhase = LED_SCAN_PHASE_SCAN;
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

	delete[] ledScanMenu;
	MENU* menu = new MENU[LED_MAX_DEVICES + 2];
	menu[0] = { PID::BLUETOOTH, L->MENU_BACK, Icons::back, nullptr };
	menu[1] = { PID::BT_LED_SCAN, L->MENU_RESCAN, Icons::find, nullptr };

	int count = 0;
	for (int i = 0; i < total && count < LED_MAX_DEVICES; i++) {
		BLEAdvertisedDevice device = results.getDevice(i);
		if (!ledIsCandidate(device)) continue;

		String devName = device.getName().c_str();
		String name = (device.haveName() && devName.length() > 0)
			? devName.substring(0, 14)
			: String(device.getAddress().toString().c_str());

		menu[2 + count] = { PID::BT_LED_SELECTED, name, Icons::bulb, nullptr };
		ledDevAddr[count] = device.getAddress().toString().c_str();
		ledDevType[count] = (uint8_t)device.getAddressType();
		count++;
	}

	ledScanMenu = menu;
	ledDeviceCount = count;
	cursor = 0;
	ledScanPhase = LED_SCAN_PHASE_LIST;
	drawMenu(ledScanMenu, ledDeviceCount + 2);
}

void bluetoothLedScanLoop() {
	bool setup = isSetup();

	if (setup) {
		if (previousProcess == PID::BT_LED_SELECTED) {
			// Returning from the control screen: keep the scanned list.
			menuCancelEdit();
			BleLed::disconnect();
			if (ledScanMenu != nullptr) {
				cursor = (ledSelectedIndex >= 0 && ledSelectedIndex < ledDeviceCount)
					? ledSelectedIndex + 2 : 0;
				ledScanPhase = LED_SCAN_PHASE_LIST;
				drawMenu(ledScanMenu, ledDeviceCount + 2);
				return;
			}
		}
		// Fresh entry or "Rescan": drop the old list and scan again.
		BleLed::disconnect();
		delete[] ledScanMenu;
		ledScanMenu = nullptr;
		ledDeviceCount = 0;
		ledSelectedIndex = -1;
		ledStartScan();
		return;
	}

	if (ledScanPhase == LED_SCAN_PHASE_SCAN) {
		if (ledScanRunning && ledScanDone) {
			ledBuildMenu();
		} else if (ledScanRunning) {
			centeredPrint(L->TXT_SCANNING, MEDIUM_TEXT, true);
			drawSpinner();
			canvas.pushSprite(0, getStatusBarHeight());
			checkExit(PID::BLUETOOTH);
			return;
		} else if (ledScanMenu == nullptr) {
			ledStartScan();
			return;
		}

		// If the scan finished while we were away, fall through to the list.
		if (ledScanPhase == LED_SCAN_PHASE_SCAN && ledScanMenu == nullptr) {
			ledStartScan();
			return;
		}
	}

	if (ledScanPhase == LED_SCAN_PHASE_LIST) {
		if (ledScanMenu != nullptr) {
			menuLoop(ledScanMenu, ledDeviceCount + 2);
		} else {
			ledStartScan();
		}
	}
}
