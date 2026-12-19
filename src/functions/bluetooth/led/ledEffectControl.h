// Inline effect (mode) control for PID::BT_LED_SELECTED.

static const int LED_MODE_MAX = 13;
static int ledMode = 1;

static int ledEffectGet(const MenuControl*) { return ledMode; }
static int ledEffectNext(const MenuControl*, int v, int dir) {
	v += dir;
	if (v > LED_MODE_MAX) v = 1;
	if (v < 1) v = LED_MODE_MAX;
	return v;
}
static void ledEffectApply(const MenuControl*, int v) {
	ledMode = v;
	BleLed::mode((uint8_t)v);
}
static String ledEffectFormat(const MenuControl*, int v) { return String(v); }

static const MenuControl ledEffectControl = {
	MenuControlType::RANGE, nullptr, ledEffectGet, ledEffectNext,
	ledEffectApply, ledEffectApply, ledEffectFormat, nullptr, true
};

// Reset to the default state without sending anything to the strip.
static void ledEffectReset() {
	ledMode = 1;
}
