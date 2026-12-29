// PID::WIFI

void wifiMenuLoop() {
	MENU wifiMenu[] = {
		{PID::MAIN_MENU, L->MENU_BACK, Icons::back},
		{PID::WIFI_SCAN, L->MENU_SCAN, Icons::find},
		{PID::LAN_SCANNER, L->MENU_LAN_SCANNER, Icons::find},
		{PID::WEATHER, L->MENU_WIFI_WEATHER, Icons::weather},
		{PID::WIFI_DEAUTH_ALL, L->MENU_WIFI_DEAUTH_ALL, Icons::wifi_disconnect},
		{PID::WIFI_DEAUTH_DETECTOR, L->MENU_WIFI_DEAUTH_DETECTOR, Icons::shiled},
		{PID::WIFI_BEACON_SPAM, L->MENU_WIFI_BEACON_SPAM, Icons::wifi_spam},
		{PID::WIFI_PCAP_TO_HASH, "pcap -> FT Hash", Icons::convert},
		{PID::WIFI_CHANNEL_ANALYZER, L->MENU_WIFI_CHANNEL_ANALYZER, Icons::find},
		{PID::WIFI_CSI_RADAR, L->MENU_WIFI_CSI_RADAR, Icons::find},
		{PID::WIFI_WPA_BF_ALL, L->MENU_WIFI_WPA_BF_ALL, Icons::sword},
		{PID::EVIL_PORTAL, L->MENU_WIFI_EVIL_PORTAL, Icons::server},
		{PID::WEB_SERVER, L->MENU_WIFI_WEB_SERVER, Icons::server},
		{PID::LFS_WEB_UI, "LFS WEB UI", Icons::server},
		{PID::WIFI_DISCONNECT, L->MENU_WIFI_DISCONNECT, Icons::wifi_disconnect},
	};
	int wifiMenuSize = sizeof(wifiMenu) / sizeof(MENU);

	if (isSetup()) {
		cursor = 0;
		drawMenu(wifiMenu, wifiMenuSize);
	}
	menuLoop(wifiMenu, wifiMenuSize);
}
