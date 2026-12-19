// PID::NRF_CONFIG_PINS

void nrfConfigurePinsMenuLoop() {
	MENU nrfConfigMenu[] = {
		{PID::NRF, L->MENU_BACK, Icons::back},
		{PID::NRF_CONFIG_PINS, "CSN pin", Icons::settings, Settings::control("nrfCsnPin")},
		{PID::NRF_CONFIG_PINS, "SCK pin", Icons::settings, Settings::control("nrfSckPin")},
		{PID::NRF_CONFIG_PINS, "MOSI pin", Icons::settings, Settings::control("nrfMosiPin")},
		{PID::NRF_CONFIG_PINS, "MISO pin", Icons::settings, Settings::control("nrfMisoPin")},
		{PID::NRF_CONFIG_PINS, "CE pin", Icons::settings, Settings::control("nrfCePin")},
		{PID::NRF_CONFIG_RESET, "reset NRF pins", Icons::rotation},
	};
	int nrfConfigMenuSize = sizeof(nrfConfigMenu) / sizeof(MENU);

	if (isSetup()) {
		if (previousProcess == PID::NRF) cursor = 0;
		drawMenu(nrfConfigMenu, nrfConfigMenuSize);
	}
	menuLoop(nrfConfigMenu, nrfConfigMenuSize);
}
