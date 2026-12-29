// PID::BT_BEACON_SPAM

void bluetoothBeaconSpamMenuLoop() {
	MENU beaconSpamMenu[] = {
		{PID::BLUETOOTH, L->MENU_BACK, Icons::back},
		{PID::BT_BEACON_SPAM_RANDOM, L->MENU_BT_BEACON_SPAM_RANDOM, Icons::bluetooth},
		{PID::BT_BEACON_SPAM_RICKROLL, L->MENU_BT_BEACON_SPAM_RICKROLL, Icons::smile},
		{PID::BT_BEACON_SPAM_DICTIONARY, L->MENU_BT_BEACON_SPAM_DICTIONARY, Icons::file},
		{PID::BT_BEACON_SPAM_CUSTOM, L->MENU_BT_BEACON_SPAM_CUSTOM, Icons::keyboard},
	};
	int beaconSpamMenuSize = sizeof(beaconSpamMenu) / sizeof(beaconSpamMenu[0]);

	if (isSetup()) {
		cursor = 0;
		drawMenu(beaconSpamMenu, beaconSpamMenuSize);
	}
	menuLoop(beaconSpamMenu, beaconSpamMenuSize);
}
