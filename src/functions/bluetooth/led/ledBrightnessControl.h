// Inline brightness control for PID::BT_LED_SELECTED.

static int ledBrightness = 100;

static int ledBrightnessGet(const MenuControl*) { return ledBrightness; }
static int ledBrightnessNext(const MenuControl*, int v, int dir) {
	v += dir * 10;
	if (v > 100) v = 0;
	if (v < 0) v = 100;
	return v;
}
static void ledBrightnessApply(const MenuControl*, int v) {
	ledBrightness = v;
	BleLed::brightness((uint8_t)v);
}
static String ledBrightnessFormat(const MenuControl*, int v) { return String(v) + "%"; }

static const MenuControl ledBrightnessControl = {
	MenuControlType::RANGE, nullptr, ledBrightnessGet, ledBrightnessNext,
	ledBrightnessApply, ledBrightnessApply, ledBrightnessFormat, nullptr, true
};

// Reset to the default state without sending anything to the strip.
static void ledBrightnessReset() {
	ledBrightness = 100;
}
