// PID::LAN_SCANNER_PORT_INFO

void lanScannerPortInfoLoop() {
	if (isSetup()) {
		if (previousProcess == PID::LAN_SCANNER_PORTS) {
			lanScannerPortSelectedIndex = cursor - 2;
		}
		if (lanScannerPortSelectedIndex >= 0 &&
				lanScannerPortSelectedIndex < lanScannerOpenPortCount) {
			LanScannerOpenPort& entry =
				lanScannerOpenPorts[lanScannerPortSelectedIndex];
			String lines[] = {
				lanScannerPortTargetIp.toString() + ":" + String(entry.port),
				entry.name != nullptr ? entry.name : L->TXT_NA,
			};
			centeredPrintRows(lines, 2, MEDIUM_TEXT);
		} else {
			String lines[] = {L->TXT_NA};
			centeredPrintRows(lines, 1, MEDIUM_TEXT);
		}
	}

	// checkExit() does not touch previousProcess, and the ports screen uses it to
	// tell "came back from a port" apart from "user pressed rescan". Record the
	// origin so returning restores the existing results instead of rescanning.
	if (checkExit(PID::LAN_SCANNER_PORTS)) {
		previousProcess = PID::LAN_SCANNER_PORT_INFO;
	}
}
