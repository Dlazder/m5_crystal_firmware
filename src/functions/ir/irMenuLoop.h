// PID::IR

void irMenuLoop() {
	MENU irMenu[] = {
		{PID::MAIN_MENU, L->MENU_BACK, Icons::back},
		{PID::IR_READ, L->MENU_IR_READ},
		{PID::IR_SEND, L->MENU_IR_SEND},
		{PID::IR_TV_B_GONE, L->MENU_IR_TV_B_GONE, Icons::sword},
		{PID::IR_CONFIG_PINS, "configure pins", Icons::settings},
#ifdef IR_USE_RMT
		{PID::PLACEHOLDER, "IR RX: GPIO", nullptr, Settings::control("irRxGpio")},
#endif
	};
	int irMenuSize = sizeof(irMenu) / sizeof(MENU);

	if (isSetup()) {
		cursor = 0;
		drawMenu(irMenu, irMenuSize);
	}
	menuLoop(irMenu, irMenuSize);
}
