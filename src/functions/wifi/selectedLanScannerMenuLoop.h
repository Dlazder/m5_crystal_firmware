// PID::LAN_SCANNER_SELECTED

void selectedLanScannerMenuLoop() {
	MENU selectedLanScannerMenu[] = {
		{PID::LAN_SCANNER, L->MENU_BACK, Icons::back},
		{PID::LAN_SCANNER_INFO, L->MENU_WIFI_INFO, Icons::info},
		{PID::LAN_SCANNER_PORTS, L->MENU_LAN_PORTS, Icons::find},
		{PID::LAN_SCANNER_PORT_SCAN, L->MENU_LAN_PORT_SCAN, Icons::find},
		{PID::LAN_SCANNER_DEAUTH, L->MENU_WIFI_DEAUTH, Icons::wifi},
	};
	int selectedLanScannerMenuSize =
		sizeof(selectedLanScannerMenu) / sizeof(selectedLanScannerMenu[0]);

	if (isSetup()) {
		if (previousProcess == PID::LAN_SCANNER) {
			lanScannerSelectedIndex = cursor - 2;
		}
		if (lanScannerSelectedIndex < 0 ||
				lanScannerSelectedIndex >= lanScannerDeviceCount) {
			lanScannerSelectedIndex = 0;
		}
		cursor = 0;
		drawMenu(selectedLanScannerMenu, selectedLanScannerMenuSize);
	}
	menuLoop(selectedLanScannerMenu, selectedLanScannerMenuSize);
}
