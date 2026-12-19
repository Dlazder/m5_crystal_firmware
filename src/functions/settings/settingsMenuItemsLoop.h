// PID::SETTINGS_MENU_ITEMS

void settingsMenuItemsLoop() {
	MENU settingsMenuItemsMenu[] = {
		{PID::SETTINGS_UI, L->MENU_BACK, Icons::back},
		{PID::PLACEHOLDER, L->MENU_WIFI, Icons::view, Settings::control("showMenuWifi")},
		{PID::PLACEHOLDER, L->MENU_BT, Icons::view, Settings::control("showMenuBt")},
		{PID::PLACEHOLDER, L->MENU_NFC, Icons::view, Settings::control("showMenuNfc")},
		{PID::PLACEHOLDER, L->MENU_IR, Icons::view, Settings::control("showMenuIr")},
		{PID::PLACEHOLDER, L->MENU_USB, Icons::view, Settings::control("showMenuUsb")},
		{PID::PLACEHOLDER, "RF", Icons::view, Settings::control("showMenuRf")},
		{PID::PLACEHOLDER, "NRF", Icons::view, Settings::control("showMenuNrf")},
		{PID::PLACEHOLDER, L->MENU_UART, Icons::view, Settings::control("showMenuUart")},
		{PID::PLACEHOLDER, L->MENU_FILES, Icons::view, Settings::control("showMenuFiles")},
		{PID::PLACEHOLDER, L->MENU_OTHER, Icons::view, Settings::control("showMenuOther")},
	};
	int settingsMenuItemsMenuSize = sizeof(settingsMenuItemsMenu) / sizeof(MENU);

	if (isSetup()) {
		cursor = 0;
		drawMenu(settingsMenuItemsMenu, settingsMenuItemsMenuSize);
	}
	menuLoop(settingsMenuItemsMenu, settingsMenuItemsMenuSize);
}
