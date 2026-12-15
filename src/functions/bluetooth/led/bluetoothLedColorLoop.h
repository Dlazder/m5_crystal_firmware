// PID::BT_LED_COLOR

static void _ledColorDraw() {
	canvas.clear();

	int squareSize = 10;
	int gap = 4;
	int borderPad = 2;
	int totalWidth = LED_COLOR_COUNT * squareSize + (LED_COLOR_COUNT - 1) * gap;
	int startX = (canvas.width() - totalWidth) / 2;

	canvas.setTextColor(FGCOLOR, BGCOLOR);
	canvas.setTextSize(MEDIUM_TEXT);
	int textY = canvas.height() / 2 - canvas.fontHeight();
	int squaresY = canvas.height() / 2 + gap;

	canvas.drawCenterString(LED_COLOR_NAMES[ledColorIndex], canvas.width() / 2, textY);

	for (int i = 0; i < LED_COLOR_COUNT; i++) {
		int x = startX + i * (squareSize + gap);
		canvas.fillRect(x, squaresY, squareSize, squareSize, LED_COLOR_SWATCHES[i]);
		if (i == ledColorIndex) {
			canvas.drawRect(x - borderPad, squaresY - borderPad,
				squareSize + borderPad * 2, squareSize + borderPad * 2, FGCOLOR);
		}
	}

	drawHintRange();
}

void bluetoothLedColorLoop() {
	bool setup = isSetup();
	if (!BleLed::isConnected()) {
		if (setup) updateTimer();
		centeredPrint(L->TXT_DISCONNECTED, MEDIUM_TEXT);
		checkExit(PID::BT_LED);
		return;
	}

	if (setup) {
		updateTimer();
		_ledColorDraw();
	}

	if ((isBtnAWasPressed() || isKbRightPressed()) && checkTimer(100)) {
		ledColorIndex = (ledColorIndex + 1) % LED_COLOR_COUNT;
		BleLed::color(LED_COLORS[ledColorIndex][0],
			LED_COLORS[ledColorIndex][1],
			LED_COLORS[ledColorIndex][2]);
		_ledColorDraw();
	}

	if ((isBtnPWRWasPressed() || isKbLeftPressed()) && checkTimer(100)) {
		ledColorIndex = (ledColorIndex + LED_COLOR_COUNT - 1) % LED_COLOR_COUNT;
		BleLed::color(LED_COLORS[ledColorIndex][0],
			LED_COLORS[ledColorIndex][1],
			LED_COLORS[ledColorIndex][2]);
		_ledColorDraw();
	}

	checkExit(PID::BT_LED);
}
