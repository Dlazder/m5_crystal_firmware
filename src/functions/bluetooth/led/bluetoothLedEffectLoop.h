// PID::BT_LED_EFFECT

static void _ledEffectDraw() {
	canvas.clear();
	canvas.setTextColor(FGCOLOR, BGCOLOR);
	canvas.setTextSize(BIG_TEXT);
	String text = String(ledMode);
	canvas.drawCenterString(text.c_str(), canvas.width() / 2, (canvas.height() - canvas.fontHeight()) / 2);
	drawHintRange();
}

void bluetoothLedEffectLoop() {
	bool setup = isSetup();
	if (!BleLed::isConnected()) {
		if (setup) updateTimer();
		centeredPrint(L->TXT_DISCONNECTED, MEDIUM_TEXT);
		checkExit(PID::BT_LED);
		return;
	}

	if (setup) {
		updateTimer();
		_ledEffectDraw();
	}

	if ((isBtnAWasPressed() || isKbRightPressed()) && checkTimer(100)) {
		ledMode = (ledMode % LED_MODE_MAX) + 1;
		BleLed::mode((uint8_t)ledMode);
		_ledEffectDraw();
	}

	if ((isBtnPWRWasPressed() || isKbLeftPressed()) && checkTimer(100)) {
		ledMode = (ledMode <= 1) ? LED_MODE_MAX : ledMode - 1;
		BleLed::mode((uint8_t)ledMode);
		_ledEffectDraw();
	}

	checkExit(PID::BT_LED);
}
