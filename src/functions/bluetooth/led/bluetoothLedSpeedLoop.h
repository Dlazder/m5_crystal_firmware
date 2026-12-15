// PID::BT_LED_SPEED

static void _ledSpeedDraw() {
	canvas.clear();
	canvas.setTextColor(FGCOLOR, BGCOLOR);
	canvas.setTextSize(MEDIUM_TEXT);

	int centerY = canvas.height() / 2;
	String text = String(ledSpeed) + "%";
	canvas.drawCenterString(text.c_str(), canvas.width() / 2, centerY - canvas.fontHeight() - 6);
	drawProgressBar(ledSpeed, 100, centerY + 4);
	drawHintRange();
}

void bluetoothLedSpeedLoop() {
	bool setup = isSetup();
	if (!BleLed::isConnected()) {
		if (setup) updateTimer();
		centeredPrint(L->TXT_DISCONNECTED, MEDIUM_TEXT);
		checkExit(PID::BT_LED);
		return;
	}

	if (setup) {
		updateTimer();
		_ledSpeedDraw();
	}

	if ((isBtnAWasPressed() || isKbRightPressed()) && checkTimer(100)) {
		ledSpeed = (ledSpeed >= 100) ? 0 : ledSpeed + 10;
		BleLed::speed((uint8_t)ledSpeed);
		_ledSpeedDraw();
	}

	if ((isBtnPWRWasPressed() || isKbLeftPressed()) && checkTimer(100)) {
		ledSpeed = (ledSpeed <= 0) ? 100 : ledSpeed - 10;
		BleLed::speed((uint8_t)ledSpeed);
		_ledSpeedDraw();
	}

	checkExit(PID::BT_LED);
}
