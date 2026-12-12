// PID::LAN_SCANNER_PORT_SCAN

#define LAN_SCANNER_SINGLE_PORT_TIMEOUT_MS 2000
#define LAN_SCANNER_SINGLE_PORT_ERROR_MS 1500

enum LanScannerSinglePortState {
	LAN_SCANNER_SINGLE_PORT_INPUT,
	LAN_SCANNER_SINGLE_PORT_INVALID,
	LAN_SCANNER_SINGLE_PORT_DONE,
	LAN_SCANNER_SINGLE_PORT_NO_WIFI,
};

static LanScannerSinglePortState _lanScannerSinglePortState =
	LAN_SCANNER_SINGLE_PORT_INPUT;
static unsigned long _lanScannerSinglePortErrorUntil = 0;
static IPAddress _lanScannerSinglePortTargetIp;
static uint16_t _lanScannerSinglePortPort = 0;
static bool _lanScannerSinglePortOpen = false;

static bool _lanScannerSinglePortParse(const char* buf, uint16_t& port) {
	String input(buf);
	input.trim();
	if (input.length() == 0 || input.length() > 5) return false;

	for (size_t i = 0; i < input.length(); i++) {
		if (input[i] < '0' || input[i] > '9') return false;
	}

	long value = input.toInt();
	if (value < 1 || value > 65535) return false;

	port = (uint16_t)value;
	return true;
}

static String _lanScannerSinglePortLabel() {
	String label(_lanScannerSinglePortPort);
	const char* name = _lanScannerPortName(_lanScannerSinglePortPort);
	if (name != nullptr) {
		label += " ";
		label += name;
	}
	return label;
}

static void _lanScannerSinglePortDrawResult() {
	String lines[] = {
		_lanScannerSinglePortTargetIp.toString() + ":" +
			String(_lanScannerSinglePortPort),
		_lanScannerSinglePortLabel(),
		_lanScannerSinglePortOpen ? L->TXT_PORT_OPEN : L->TXT_PORT_CLOSED,
	};
	centeredPrintRows(lines, 3, MEDIUM_TEXT);
}

static void _lanScannerSinglePortScan() {
	_lanScannerSinglePortOpen = false;

	if (_lanScannerSinglePortTargetIp != IPAddress(0, 0, 0, 0)) {
		WiFiClient client;
		_lanScannerSinglePortOpen = client.connect(
			_lanScannerSinglePortTargetIp,
			_lanScannerSinglePortPort,
			LAN_SCANNER_SINGLE_PORT_TIMEOUT_MS
		);
		client.stop();
	}

	Serial.printf("[lan] port %d on %s: %s\n",
		_lanScannerSinglePortPort,
		_lanScannerSinglePortTargetIp.toString().c_str(),
		_lanScannerSinglePortOpen ? "open" : "closed");

	_lanScannerSinglePortState = LAN_SCANNER_SINGLE_PORT_DONE;
	_lanScannerSinglePortDrawResult();
	if (_lanScannerSinglePortOpen) soundSuccess();
	else soundError();
}

void lanScannerPortScanLoop() {
	if (isSetup()) {
		_lanScannerSinglePortState = LAN_SCANNER_SINGLE_PORT_INPUT;
		_lanScannerSinglePortPort = 0;
		_lanScannerSinglePortOpen = false;

		if (lanScannerSelectedIndex >= 0 &&
				lanScannerSelectedIndex < lanScannerDeviceCount) {
			_lanScannerSinglePortTargetIp =
				lanScannerDevices[lanScannerSelectedIndex].ip;
		} else {
			_lanScannerSinglePortTargetIp = IPAddress(0, 0, 0, 0);
		}

		if (WiFi.status() != WL_CONNECTED) {
			_lanScannerSinglePortState = LAN_SCANNER_SINGLE_PORT_NO_WIFI;
			centeredPrint(L->TXT_WIFI_NOT_CONNECTED, MEDIUM_TEXT);
		} else if (_lanScannerSinglePortTargetIp == IPAddress(0, 0, 0, 0)) {
			_lanScannerSinglePortState = LAN_SCANNER_SINGLE_PORT_NO_WIFI;
			centeredPrint(L->TXT_NA, MEDIUM_TEXT);
		} else {
			kbReset();
			drawKeyboardUi();
			updateTimer();
		}
	}

	if (_lanScannerSinglePortState == LAN_SCANNER_SINGLE_PORT_NO_WIFI) {
		checkExit(PID::LAN_SCANNER_SELECTED);
		return;
	}

	if (_lanScannerSinglePortState == LAN_SCANNER_SINGLE_PORT_INPUT) {
		keyboardLoop(
			[]() {
				kbEnd();
				DISP.clear();
				changeProcess(PID::LAN_SCANNER_SELECTED);
			},
			[](const char* buf) {
				uint16_t port = 0;
				if (!_lanScannerSinglePortParse(buf, port)) {
					_lanScannerSinglePortState = LAN_SCANNER_SINGLE_PORT_INVALID;
					_lanScannerSinglePortErrorUntil =
						millis() + LAN_SCANNER_SINGLE_PORT_ERROR_MS;
					String lines[] = {L->TXT_ERROR, "1-65535"};
					centeredPrintRows(lines, 2, MEDIUM_TEXT);
					soundError();
					return;
				}

				_lanScannerSinglePortPort = port;
				_lanScannerSinglePortScan();
			},
			nullptr
		);
		return;
	}

	if (_lanScannerSinglePortState == LAN_SCANNER_SINGLE_PORT_INVALID) {
		if (millis() >= _lanScannerSinglePortErrorUntil) {
			_lanScannerSinglePortState = LAN_SCANNER_SINGLE_PORT_INPUT;
			kbReset();
			drawKeyboardUi();
			updateTimer();
		}
		checkExit(PID::LAN_SCANNER_SELECTED);
		return;
	}

	if (_lanScannerSinglePortState == LAN_SCANNER_SINGLE_PORT_DONE) {
		checkExit(PID::LAN_SCANNER_SELECTED);
		return;
	}
}
