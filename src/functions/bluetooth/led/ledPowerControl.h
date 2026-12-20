// Inline power control for PID::BT_LED_SELECTED.

static bool ledPowerOn = false;

static int ledPowerGet(const MenuControl*) { return ledPowerOn ? 1 : 0; }
static int ledPowerNext(const MenuControl*, int v, int) { return v ? 0 : 1; }
static void ledPowerCommit(const MenuControl*, int v) {
	ledPowerOn = (v != 0);
	BleLed::power(ledPowerOn);
}

static const MenuControl ledPowerControl = {
	MenuControlType::TOGGLE, nullptr, ledPowerGet, ledPowerNext,
	nullptr, ledPowerCommit, nullptr, nullptr, false
};

// Reset to the default state without sending anything to the strip
// (connecting must not turn it on).
static void ledPowerReset() {
	ledPowerOn = false;
}
