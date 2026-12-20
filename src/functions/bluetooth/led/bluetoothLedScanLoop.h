// PID::BT_LED_SCAN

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
static volatile bool ledScanTaskAlive = false;
static volatile bool ledScanCancel = false;
static volatile bool ledScanStarted = false;
static volatile bool ledScanTimeout = false;
static uint32_t ledScanStartMs = 0;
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

// Abort a scan that is still in progress when leaving the LED screens.
void ledCancelScan() {
	if (!ledScanRunning && !ledScanTaskAlive && !ledScanStarted) return;

	Serial.printf("[led] cancelling scan (alive=%d started=%d done=%d)\n",
		(int)ledScanTaskAlive, (int)ledScanStarted, (int)ledScanDone);
	ledScanCancel = true;
	uint32_t start = millis();
	while (ledScanTaskAlive && millis() - start < 1000) delay(5);
	if (ledScanStarted && !ledScanDone) {
		BLEDevice::getScan()->stop();
	}
	ledScanCancel = false;
	ledScanRunning = false;
	ledScanDone = false;
	ledScanStarted = false;
	ledScanTimeout = false;
}

static void ledScanComplete(BLEScanResults results) {
	(void)results;
	ledScanDone = true;
}

static void ledScanTaskFunc(void* param) {
	delay(20);
	BLEDevice::init("");

	if (ledScanCancel) {
		ledScanTaskAlive = false;
		vTaskDelete(NULL);
		return;
	}

	BLEScan* scan = BLEDevice::getScan();
	scan->setActiveScan(true);
	scan->setInterval(100);
	scan->setWindow(99);
	scan->clearResults();
	Serial.printf("[led] scan starting, heap=%u max=%u\n",
		(unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());

	// Non-blocking scan: the completion callback sets ledScanDone. A blocking
	// start() waits forever on a library semaphore if no completion event
	// arrives (e.g. after a failed/lingering connection), freezing the UI.
	bool started = scan->start(6, ledScanComplete, false);
	ledScanStarted = true;
	if (!started) {
		Serial.println("[led] scan start failed");
		ledScanDone = true;
	} else if (ledScanCancel) {
		scan->stop();
		ledScanDone = true;
	}

	ledScanTaskAlive = false;
	vTaskDelete(NULL);
}

static void ledStartScan() {
	ledScanPhase = LED_SCAN_PHASE_SCAN;
	if (ledScanRunning) return;

	ledScanDone = false;
	ledScanTimeout = false;
	ledScanStarted = false;
	ledScanCancel = false;
	ledScanRunning = true;
	ledScanStartMs = millis();
	ledScanTaskAlive = true;

	Serial.printf("[led] scan task: heap=%u max=%u\n",
		(unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
	if (xTaskCreate(ledScanTaskFunc, "ledScan", 5120, NULL, 1, &ledScanTask) != pdPASS) {
		Serial.printf("[led] scan task create failed, heap=%u max=%u\n",
			(unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
		ledScanTaskAlive = false;
		ledScanRunning = false;
		ledScanTimeout = true; // reuse failure state so the UI does not spin forever
	}
}

static void ledBuildMenu() {
	ledScanRunning = false;
	ledScanStarted = false;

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
		Serial.printf("[led] candidate %d: %s addr=%s type=%u rssi=%d\n",
			count, name.c_str(), ledDevAddr[count].c_str(),
			(unsigned)ledDevType[count], (int)device.getRSSI());
		count++;
	}

	ledScanMenu = menu;
	ledDeviceCount = count;
	Serial.printf("[led] scan done: %d results, %d LED candidates, heap=%u max=%u\n",
		total, count, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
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
		// If a previous scan is still running, let it finish instead of
		// starting a second one on top of it.
		if (ledScanRunning && !ledScanDone) {
			ledScanPhase = LED_SCAN_PHASE_SCAN;
			return;
		}
		ledScanRunning = false;
		ledScanDone = false;
		ledScanTimeout = false;
		ledStartScan();
		return;
	}

	if (ledScanPhase == LED_SCAN_PHASE_SCAN) {
		if (ledScanTimeout) {
			Serial.printf("[led] scan failed, heap=%u max=%u\n",
				(unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
			String lines[] = { L->TXT_FAILED, "no memory" };
			centeredPrintRows(lines, 2, MEDIUM_TEXT);
			if (isBtnAWasPressed() || isBtnBWasPressed() || isKbEscPressed() || isKbEnterPressed()) {
				ledScanTimeout = false;
				ledStartScan();
			} else if (checkExit(PID::BLUETOOTH)) {
				ledScanTimeout = false;
			}
			return;
		}
		if (ledScanRunning && ledScanDone) {
			ledBuildMenu();
		} else if (ledScanRunning) {
			// Safety net: if the controller never delivers the scan-complete
			// event, stop scanning after 12 s and use what was collected.
			if (millis() - ledScanStartMs > 12000) {
				Serial.println("[led] scan timeout, stopping");
				BLEDevice::getScan()->stop();
				ledScanDone = true;
				return;
			}
			centeredPrint(L->TXT_SCANNING, MEDIUM_TEXT, true);
			drawSpinner();
			canvas.pushSprite(0, getStatusBarHeight());
			checkExit(PID::BLUETOOTH);
			return;
		} else if (ledScanMenu == nullptr) {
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
