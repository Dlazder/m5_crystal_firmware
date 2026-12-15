// PID::BT_LED_POWER

static void _ledPowerDraw() {
	canvas.clear();
	canvas.setTextColor(FGCOLOR, BGCOLOR);
	canvas.setTextSize(BIG_TEXT);
	String text = ledPowerOn ? L->TXT_ON : L->TXT_OFF;
	canvas.drawCenterString(text.c_str(), canvas.width() / 2, (canvas.height() - canvas.fontHeight()) / 2);
	drawHintSwitch();
}

void bluetoothLedPowerLoop() {
	bool setup = isSetup();
	if (!BleLed::isConnected()) {
		if (setup) updateTimer();
		centeredPrint(L->TXT_DISCONNECTED, MEDIUM_TEXT);
		checkExit(PID::BT_LED);
		return;
	}

	if (setup) {
		updateTimer();
		_ledPowerDraw();
	}

	if ((isBtnAWasPressed() || isKbEnterPressed()) && checkTimer(100)) {
		ledPowerOn = !ledPowerOn;
		BleLed::power(ledPowerOn);
		_ledPowerDraw();
	}

	checkExit(PID::BT_LED);
}
