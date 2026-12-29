// PID::WIFI_BEACON_SPAM

void wifiBeaconSpamMenuLoop() {
	MENU beaconSpamMenu[] = {
		{PID::WIFI, L->MENU_BACK, Icons::back},
		{PID::WIFI_BEACON_SPAM_RANDOM, L->MENU_WIFI_BEACON_SPAM_RANDOM, Icons::wifi},
		{PID::WIFI_BEACON_SPAM_RICKROLL, L->MENU_WIFI_BEACON_SPAM_RICKROLL, Icons::smile},
		{PID::WIFI_BEACON_SPAM_DICTIONARY, L->MENU_WIFI_BEACON_SPAM_DICTIONARY, Icons::file},
	};
	int beaconSpamMenuSize = sizeof(beaconSpamMenu) / sizeof(beaconSpamMenu[0]);

	if (isSetup()) {
		cursor = 0;
		drawMenu(beaconSpamMenu, beaconSpamMenuSize);
	}
	menuLoop(beaconSpamMenu, beaconSpamMenuSize);
}
