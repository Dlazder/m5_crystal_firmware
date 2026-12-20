#pragma once
// Inline menu control: a menu item can carry one of these to be edited in place
// (checkbox for TOGGLE, right-aligned value with left/right stepping for
// RANGE/LIST) instead of opening a separate process.
//
// The menu only knows this struct. Settings implement it via an adapter in the
// settings service (persisted, validated); feature screens can define controls
// backed by their own state (e.g. a BLE LED strip).

#include <Arduino.h>

enum class MenuControlType : uint8_t {
	TOGGLE, // 0/1, flipped by Enter, drawn as a checkbox
	RANGE,  // numeric value changed by left/right
	LIST,   // one of `values` (format supplies the label)
};

struct MenuControl {
	MenuControlType type;
	void* ctx; // control state, for the callbacks below

	int (*get)(const MenuControl* c);
	// Value after moving one step in `dir` (+1/-1). Required.
	int (*next)(const MenuControl* c, int v, int dir);

	// Applied on every step while editing (live controls); nullptr otherwise.
	void (*preview)(const MenuControl* c, int v);
	// Applied on confirm (and directly for TOGGLE).
	void (*commit)(const MenuControl* c, int v);

	// Text shown to the right of the label; nullptr = String(v).
	String (*format)(const MenuControl* c, int v);
	// Optional "!" marker (e.g. a pin conflict); nullptr = no conflict.
	bool (*isConflict)(const MenuControl* c, int v);

	// true: steps call preview() immediately and ESC restores the original value
	// (after preview(original)); false: only commit() applies the value.
	bool live;
};
