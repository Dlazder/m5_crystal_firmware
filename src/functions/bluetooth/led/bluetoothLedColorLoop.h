// PID::BT_LED_COLOR

static float ledColorPickerHue = 0.0f; // 0..360
static float ledColorPickerSat = 0.0f; // 0..1 (0 = white)
static float ledColorPickerPrevHue = 0.0f;
static float ledColorPickerPrevSat = 0.0f;
static uint8_t ledColorPickerR = 255;
static uint8_t ledColorPickerG = 0;
static uint8_t ledColorPickerB = 0;

static M5Canvas ledColorWheel(&DISP);
static bool ledColorWheelReady = false;
static int ledColorDrawTimer = 0;
static float ledColorSmoothX = 0.0f;
static float ledColorSmoothY = 0.0f;

static void ledColorPickerHsvToRgb(float h, float s, uint8_t& r, uint8_t& g, uint8_t& b) {
	h = fmodf(h, 360.0f);
	if (h < 0) h += 360.0f;
	float hp = h / 60.0f;
	float c = s; // value = 100%
	float x = c * (1.0f - fabsf(fmodf(hp, 2.0f) - 1.0f));
	float r1 = 0, g1 = 0, b1 = 0;
	if (hp < 1)      { r1 = c; g1 = x; }
	else if (hp < 2) { r1 = x; g1 = c; }
	else if (hp < 3) { g1 = c; b1 = x; }
	else if (hp < 4) { g1 = x; b1 = c; }
	else if (hp < 5) { r1 = x; b1 = c; }
	else             { r1 = c; b1 = x; }
	float m = 1.0f - c;
	r = (uint8_t)((r1 + m) * 255.0f + 0.5f);
	g = (uint8_t)((g1 + m) * 255.0f + 0.5f);
	b = (uint8_t)((b1 + m) * 255.0f + 0.5f);
}

static void ledColorPickerUpdateRgb() {
	ledColorPickerHsvToRgb(ledColorPickerHue, ledColorPickerSat,
		ledColorPickerR, ledColorPickerG, ledColorPickerB);
}

// Reset to the default state without sending anything to the strip.
static void ledColorPickerReset() {
	ledColorPickerHue = 0.0f;
	ledColorPickerSat = 0.0f;
	ledColorPickerPrevHue = ledColorPickerHue;
	ledColorPickerPrevSat = ledColorPickerSat;
	ledColorPickerUpdateRgb();
}

static void ledColorPickerDrawWheel(M5Canvas& spr, int radius) {
	int d = radius * 2 + 1;
	spr.fillSprite(BGCOLOR);
	for (int y = 0; y < d; y++) {
		for (int x = 0; x < d; x++) {
			float dx = (float)(x - radius);
			float dy = (float)(y - radius);
			float dist = sqrtf(dx * dx + dy * dy);
			if (dist > (float)radius) continue;
			float hue = atan2f(dy, dx) * 180.0f / PI;
			if (hue < 0) hue += 360.0f;
			uint8_t r, g, b;
			ledColorPickerHsvToRgb(hue, dist / (float)radius, r, g, b);
			spr.drawPixel(x, y, lgfx::color565(r, g, b));
		}
	}
}

static void ledColorPickerDrawFrame(int cx, int cy, int radius) {
	canvas.fillSprite(BGCOLOR);

	if (ledColorWheelReady) {
		ledColorWheel.pushSprite(&canvas, cx - radius, cy - radius);
	}

	// Previous (applied) color marker on the disc.
	float prevHueRad = ledColorPickerPrevHue * PI / 180.0f;
	int px = cx + (int)lroundf(cosf(prevHueRad) * ledColorPickerPrevSat * radius);
	int py = cy + (int)lroundf(sinf(prevHueRad) * ledColorPickerPrevSat * radius);
	canvas.drawCircle(px, py, 3, TFT_BLACK);
	canvas.fillCircle(px, py, 2, TFT_WHITE);

	// Selection circle at the current hue/saturation.
	float hueRad = ledColorPickerHue * PI / 180.0f;
	int mx = cx + (int)lroundf(cosf(hueRad) * ledColorPickerSat * radius);
	int my = cy + (int)lroundf(sinf(hueRad) * ledColorPickerSat * radius);
	const int mr = 6;
	canvas.drawCircle(mx, my, mr + 1, TFT_BLACK);
	canvas.drawCircle(mx, my, mr, TFT_WHITE);
	canvas.drawCircle(mx, my, 2, TFT_BLACK);

	// Current and previous color previews in one horizontal row, RGB below.
	int panelX = cx + radius + 10;
	const int swatchGap = 5;
	const int swatchH = 26;
	int swatchW = (canvas.width() - panelX - 4 - swatchGap) / 2;
	int swatchY = 8;
	uint8_t prevR, prevG, prevB;
	ledColorPickerHsvToRgb(ledColorPickerPrevHue, ledColorPickerPrevSat, prevR, prevG, prevB);
	canvas.fillRect(panelX, swatchY, swatchW, swatchH,
		lgfx::color565(ledColorPickerR, ledColorPickerG, ledColorPickerB));
	canvas.fillRect(panelX + swatchW + swatchGap, swatchY, swatchW, swatchH,
		lgfx::color565(prevR, prevG, prevB));

	canvas.setTextColor(FGCOLOR, BGCOLOR);
	canvas.setTextSize(SMALL_TEXT);
	int lineH = canvas.fontHeight();
	int textX = panelX;
	int ty = swatchY + swatchH + 4;
	canvas.setCursor(textX, ty);
	canvas.print(String("R ") + (int)ledColorPickerR);
	canvas.setCursor(textX, ty + lineH);
	canvas.print(String("G ") + (int)ledColorPickerG);
	canvas.setCursor(textX, ty + lineH * 2);
	canvas.print(String("B ") + (int)ledColorPickerB);

	drawHintSwitch();
}

void bluetoothLedColorLoop() {
	bool setup = isSetup();

	if (!hasImu) {
		if (setup) centeredPrint("no gyroscope", MEDIUM_TEXT);
		checkExit();
		return;
	}

	if (!BleLed::isConnected()) {
		if (ledColorWheelReady) {
			ledColorWheel.deleteSprite();
			ledColorWheelReady = false;
		}
		centeredPrint(L->TXT_DISCONNECTED, MEDIUM_TEXT);
		if (isBtnAWasPressed() || isBtnBWasPressed() || isKbEscPressed() || isKbEnterPressed()) {
			BleLed::disconnect();
			changeProcess(PID::BT_LED_SCAN);
		}
		return;
	}

	int hintH = 16;
	int availH = canvas.height() - hintH;
	if (availH < 24) availH = canvas.height();
	int radius = min(availH, canvas.height()) / 2 - 4;
	if (radius < 8) radius = 8;
	int cx = 6 + radius;
	int cy = availH / 2 + 1;

	if (setup) {
		ledColorWheelReady = false;
		ledColorWheel.deleteSprite();
		if (psramFound()) ledColorWheel.setPsram(true);
		int d = radius * 2 + 1;
		ledColorWheel.setColorDepth(canvasColorDepth);
		if (ledColorWheel.createSprite(d, d) != nullptr) {
			ledColorPickerDrawWheel(ledColorWheel, radius);
			ledColorWheelReady = true;
		}

		float ax, ay, az;
		DEVICE.Imu.getAccelData(&ax, &ay, &az);
		ledColorSmoothX = ax;
		ledColorSmoothY = ay;
		ledColorDrawTimer = globalTimer - 1000;
	}

	if (checkExit()) {
		if (ledColorWheelReady) {
			ledColorWheel.deleteSprite();
			ledColorWheelReady = false;
		}
		return;
	}

	if (isBtnAWasPressed() || isKbEnterPressed()) {
		BleLed::color(ledColorPickerR, ledColorPickerG, ledColorPickerB);
		ledColorPickerPrevHue = ledColorPickerHue;
		ledColorPickerPrevSat = ledColorPickerSat;
	}

	if (!checkTimer(40, true, &ledColorDrawTimer)) return;

	float ax, ay, az;
	DEVICE.Imu.getAccelData(&ax, &ay, &az);
	ledColorSmoothX = ledColorSmoothX * 0.7f + ax * 0.3f;
	ledColorSmoothY = ledColorSmoothY * 0.7f + ay * 0.3f;

	const float GYRO_MAX = 0.8f;
	float tiltX = constrain(IMU_KB_X(ledColorSmoothX, ledColorSmoothY), -GYRO_MAX, GYRO_MAX) / GYRO_MAX;
	float tiltY = constrain(IMU_KB_Y(ledColorSmoothX, ledColorSmoothY), -GYRO_MAX, GYRO_MAX) / GYRO_MAX;
	float mag = sqrtf(tiltX * tiltX + tiltY * tiltY);
	if (mag > 1.0f) {
		tiltX /= mag;
		tiltY /= mag;
		mag = 1.0f;
	}

	float hue = atan2f(tiltY, tiltX) * 180.0f / PI;
	if (hue < 0) hue += 360.0f;
	ledColorPickerHue = hue;
	ledColorPickerSat = mag;
	ledColorPickerUpdateRgb();

	ledColorPickerDrawFrame(cx, cy, radius);
}
