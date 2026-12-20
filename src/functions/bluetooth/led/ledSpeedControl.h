// Inline speed control for PID::BT_LED_SELECTED.

static int ledSpeed = 50;

static int ledSpeedGet(const MenuControl*) { return ledSpeed; }
static int ledSpeedNext(const MenuControl*, int v, int dir) {
	v += dir * 10;
	if (v > 100) v = 0;
	if (v < 0) v = 100;
	return v;
}
static void ledSpeedApply(const MenuControl*, int v) {
	ledSpeed = v;
	BleLed::speed((uint8_t)v);
}
static String ledSpeedFormat(const MenuControl*, int v) { return String(v) + "%"; }

static const MenuControl ledSpeedControl = {
	MenuControlType::RANGE, nullptr, ledSpeedGet, ledSpeedNext,
	ledSpeedApply, ledSpeedApply, ledSpeedFormat, nullptr, true
};

// Reset to the default state without sending anything to the strip.
static void ledSpeedReset() {
	ledSpeed = 50;
}
