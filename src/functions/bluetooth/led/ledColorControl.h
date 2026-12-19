// Inline color control for PID::BT_LED_SELECTED.

static const uint8_t LED_COLORS[][3] = {
	{ 255,   0,   0 }, // red
	{   0, 255,   0 }, // green
	{   0,   0, 255 }, // blue
	{ 255, 255, 255 }, // white
	{ 255, 160,  60 }, // warm
	{   0, 255, 255 }, // cyan
	{ 255,   0, 255 }, // magenta
	{ 255, 255,   0 }, // yellow
};
static const char* const LED_COLOR_NAMES[] = {
	"RED", "GREEN", "BLUE", "WHITE", "WARM", "CYAN", "MAGENTA", "YELLOW",
};
static const int LED_COLOR_COUNT = sizeof(LED_COLORS) / sizeof(LED_COLORS[0]);

static int ledColorIndex = 0;

static int ledColorGet(const MenuControl*) { return ledColorIndex; }
static int ledColorNext(const MenuControl*, int v, int dir) {
	return (v + dir + LED_COLOR_COUNT) % LED_COLOR_COUNT;
}
static void ledColorApply(const MenuControl*, int v) {
	ledColorIndex = v;
	BleLed::color(LED_COLORS[v][0], LED_COLORS[v][1], LED_COLORS[v][2]);
}
static String ledColorFormat(const MenuControl*, int v) { return LED_COLOR_NAMES[v]; }

static const MenuControl ledColorControl = {
	MenuControlType::LIST, nullptr, ledColorGet, ledColorNext,
	ledColorApply, ledColorApply, ledColorFormat, nullptr, true
};

// Reset to the default state without sending anything to the strip.
static void ledColorReset() {
	ledColorIndex = 0;
}
