// PID::LAN_SCANNER_INFO

void lanScannerInfoLoop() {
	if (isSetup()) {
		if (lanScannerSelectedIndex >= 0 &&
				lanScannerSelectedIndex < lanScannerDeviceCount) {
			LanScannerDevice& device = lanScannerDevices[lanScannerSelectedIndex];
			String lines[] = {
				device.ip.toString(),
				device.mac,
			};
			centeredPrintRows(lines, 2, MEDIUM_TEXT);
		} else {
			String lines[] = {L->TXT_NA};
			centeredPrintRows(lines, 1, MEDIUM_TEXT);
		}
	}

	checkExit();
}
