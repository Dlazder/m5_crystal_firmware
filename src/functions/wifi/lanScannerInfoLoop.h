// PID::LAN_SCANNER_INFO

void lanScannerInfoLoop() {
	if (isSetup()) {
		if (lanScannerSelectedIndex >= 0 &&
				lanScannerSelectedIndex < lanScannerDeviceCount) {
			LanScannerDevice& device = lanScannerDevices[lanScannerSelectedIndex];

			if (!device.nameResolved) {
				centeredPrint(L->TXT_WORKING, MEDIUM_TEXT);
				resolveHostName(device.ip, device.name);
				device.nameResolved = true;
			}

			String name = device.name.length() > 0
				? device.name.substring(0, 20)
				: String(L->TXT_NA);
			String lines[] = {
				name,
				device.ip.toString(),
				device.mac,
			};
			centeredPrintRows(lines, 3, MEDIUM_TEXT);
		} else {
			String lines[] = {L->TXT_NA};
			centeredPrintRows(lines, 1, MEDIUM_TEXT);
		}
	}

	checkExit();
}
