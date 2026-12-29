static int _spinnerTimer = 0;
static int _spinnerTick = 0;

/**
 * Draws a filled animated spinner onto the canvas (manual mode — no pushSprite).
 * Use after centeredPrintRows(..., true), then call canvas.pushSprite() yourself.
 */
void drawSpinner() {
	// Advance one tick per 22 ms that actually elapsed since the last draw so the
	// spinner keeps its speed even when the main loop is blocked for a while
	// (e.g. BLE advertising for 250 ms per beacon).
	int elapsed = globalTimer - _spinnerTimer;
	if (elapsed > 22) {
		int steps = elapsed / 22;
		_spinnerTick = (_spinnerTick + steps) % 36;
		_spinnerTimer += steps * 22;
	}

	const int r = 8;
	const int margin = 8;
	int cx = canvas.width() - r - margin;
	int cy = canvas.height() - r - margin;
	// Clear the previous arc so the spinner can be redrawn in place during a
	// single blocked frame without wiping the rest of the screen.
	canvas.fillRect(cx - r - 1, cy - r - 1, 2 * r + 3, 2 * r + 3, BGCOLOR);
	canvas.fillArc(cx, cy, r, r * 2 / 3, _spinnerTick * 10, _spinnerTick * 10 + 270, FGCOLOR);
}
