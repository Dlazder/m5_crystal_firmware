// PID::BT_LED_BRIGHTNESS

static void _ledBrightnessDraw() {
	canvas.clear();
	canvas.setTextColor(FGCOLOR, BGCOLOR);
	canvas.setTextSize(MEDIUM_TEXT);

	int centerY = canvas.height() / 2;
	String text = String(ledBrightness) + "%";
	canvas.drawCenterString(text.c_str(), canvas.width() / 2, centerY - canvas.fontHeight() - 6);
	drawProgressBar(ledBrightness, 100, centerY + 4);
	drawHintRange();
}

void bluetoothLedBrightnessLoop() {
	bool setup = isSetup();
	if (!BleLed::isConnected()) {
		if (setup) updateTimer();
		centeredPrint(L->TXT_DISCONNECTED, MEDIUM_TEXT);
		checkExit(PID::BT_LED);
		return;
	}

	if (setup) {
		updateTimer();
		_ledBrightnessDraw();
	}

	if ((isBtnAWasPressed() || isKbRightPressed()) && checkTimer(100)) {
		ledBrightness = (ledBrightness >= 100) ? 0 : ledBrightness + 10;
		BleLed::brightness((uint8_t)ledBrightness);
		_ledBrightnessDraw();
	}

	if ((isBtnPWRWasPressed() || isKbLeftPressed()) && checkTimer(100)) {
		ledBrightness = (ledBrightness <= 0) ? 100 : ledBrightness - 10;
		BleLed::brightness((uint8_t)ledBrightness);
		_ledBrightnessDraw();
	}

	checkExit(PID::BT_LED);
}
