// PID::UART

void uartMenuLoop() {
	MENU uartMenu[] = {
		{PID::MAIN_MENU, L->MENU_BACK, Icons::back},
		{PID::UART_TERMINAL, L->MENU_UART_TERMINAL, Icons::terminal},
		{PID::UART_TERMINAL, L->MENU_UART_SAVE_LOGS, Icons::settings, Settings::control("uartLog")},
		{PID::UART, "baud rate", Icons::settings, Settings::control("uartBaud")},
		{PID::UART, "RX pin", Icons::settings, Settings::control("uartRxPin")},
		{PID::UART, "TX pin", Icons::settings, Settings::control("uartTxPin")},
	};
	int uartMenuSize = sizeof(uartMenu) / sizeof(MENU);

	if (isSetup()) {
		cursor = 0;
		drawMenu(uartMenu, uartMenuSize);
	}
	menuLoop(uartMenu, uartMenuSize);
}
