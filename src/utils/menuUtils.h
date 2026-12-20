void drawScrollbar(int currentCursor, int totalItems, int visibleItems) {
	static int SCROLLBAR_WIDTH = 5;
	int SCROLLBAR_X = canvas.width() - SCROLLBAR_WIDTH;

	if (totalItems <= visibleItems) {
		// canvas.fillRect(SCROLLBAR_X, 0, SCROLLBAR_WIDTH, canvas.height(), BGCOLOR);
		return;
	}

	int sliderHeight = (canvas.height() * visibleItems) / totalItems;
	if (sliderHeight < 6) sliderHeight = 6;

	int availableSpace = canvas.height() - sliderHeight;
	int sliderY = (currentCursor * availableSpace) / (totalItems - 1);

	canvas.fillRect(SCROLLBAR_X, 0, SCROLLBAR_WIDTH, canvas.height(), BGCOLOR);
	canvas.fillRect(SCROLLBAR_X, sliderY, SCROLLBAR_WIDTH, sliderHeight, FGCOLOR);
	// canvas.fillRect(SCROLLBAR_X, 0, 1, canvas.height(), FGCOLOR);
	// canvas.fillRect(SCROLLBAR_X + 1, 0, 1, canvas.height(), BGCOLOR);
}

const int MENU_LABEL_MAX_CHARS = 22;
const int MENU_ICON_TEXT_GAP = 5;  // pixels between icon and text
const int MENU_CHECKBOX_SIZE = 10; // 10x10 pixels for toggle checkboxes
const int MENU_CHECKBOX_SCROLLBAR_GAP = 3; // gap between checkbox and scrollbar
const int MENU_VISIBLE_ITEMS = 5; // max menu items rendered at once

// Inline editing of a MENU::control item. While editing, the pending value
// lives here; live controls are applied step by step through preview() and
// restored by ESC, others only apply through commit() on confirm. Toggles are
// flipped directly in menuLoop.
static bool menuEditing = false;
static const MenuControl* menuEditControl = nullptr;
static int menuEditValue = 0;
static int menuEditOriginal = 0; // value before editing, restored by ESC on live controls

// Abandon an in-progress inline edit (e.g. the BLE strip disconnected while
// the user was stepping a control). Live controls are reverted first.
void menuCancelEdit() {
	if (!menuEditing) return;
	const MenuControl* c = menuEditControl;
	if (c != nullptr && c->live && c->preview != nullptr) c->preview(c, menuEditOriginal);
	menuEditing = false;
	menuEditControl = nullptr;
}

void drawMenu(MENU menu[], int size) {
	if (cursor >= size) cursor = cursor % size;
	if (cursor < 0) cursor = size - 1;
	if (cursor > 2 && size <= 2) cursor = 0;

	canvas.clear();
	// Custom text size for perfect placement of menu items
	canvas.setTextSize(MENU_TEXT);
	canvas.setCursor(0, 0);

	int start = (cursor > 2) ? (cursor - 2) : 0;

	int lineHeight = canvas.fontHeight();
	for (int i = start; i < size && i < start + MENU_VISIBLE_ITEMS; i++) {
		int y = (i - start) * lineHeight;
		bool selected = (cursor == i);
		canvas.fillRect(0, y, canvas.width(), lineHeight, selected ? FGCOLOR : BGCOLOR);
		canvas.setTextColor(selected ? BGCOLOR : FGCOLOR, selected ? FGCOLOR : BGCOLOR);

		bool hasIcon = (menu[i].icon != nullptr);
		int textX;
		if (hasIcon && iconsEnabled) {
			int iconY = y + (lineHeight - MENU_ICON_H) / 2;
			canvas.drawBitmap(5, iconY,
				menu[i].icon,
				MENU_ICON_W, MENU_ICON_H,
				selected ? BGCOLOR : FGCOLOR);
			textX = 5 + MENU_ICON_W + MENU_ICON_TEXT_GAP;
		} else {
			textX = 5;
		}
		String label = menu[i].name.substring(0, MENU_LABEL_MAX_CHARS);

		// Value of a RANGE/LIST control, right-aligned; "!" marks a reported
		// conflict, "<...>" marks the item being edited.
		const MenuControl* control = menu[i].control;
		bool isToggle = (control != nullptr && control->type == MenuControlType::TOGGLE);
		bool hasValue = (control != nullptr && !isToggle);
		String valueText = "";
		int valueX = 0;
		if (hasValue) {
			bool editing = menuEditing && selected;
			int v = editing ? menuEditValue : control->get(control);
			valueText = control->format != nullptr ? control->format(control, v) : String(v);
			if (control->isConflict != nullptr && control->isConflict(control, v)) valueText = "!" + valueText;
			if (editing) valueText = "<" + valueText + ">";
			valueX = canvas.width() - 5 /*SCROLLBAR_WIDTH*/ - MENU_CHECKBOX_SCROLLBAR_GAP - canvas.textWidth(valueText.c_str());
			// Keep the label clear of the value.
			while (label.length() > 1 && textX + canvas.textWidth(label.c_str()) + MENU_ICON_TEXT_GAP > valueX) {
				label.remove(label.length() - 1);
			}
		}

		canvas.setCursor(textX, y);
		canvas.print(label.c_str());
		if (hasValue) {
			canvas.setCursor(valueX, y);
			canvas.print(valueText.c_str());
		}

		// Draw toggle checkbox for TOGGLE controls
		if (isToggle) {
			int cbX = canvas.width() - 5 /*SCROLLBAR_WIDTH*/ - MENU_CHECKBOX_SCROLLBAR_GAP - MENU_CHECKBOX_SIZE;
			int cbY = y + (lineHeight - MENU_CHECKBOX_SIZE) / 2;
			int cbColor = selected ? BGCOLOR : FGCOLOR;
			bool isChecked = (control->get(control) != 0);
			canvas.drawRect(cbX, cbY, MENU_CHECKBOX_SIZE, MENU_CHECKBOX_SIZE, cbColor);
			if (isChecked) {
				canvas.fillRect(cbX + 2, cbY + 2, MENU_CHECKBOX_SIZE - 4, MENU_CHECKBOX_SIZE - 4, cbColor);
			}
		}
	}

	drawScrollbar(cursor, size, MENU_VISIBLE_ITEMS);
	canvas.pushSprite(0, getStatusBarOffset());
}

// Input while a control is being edited. Keyboard: left/right (or up/down) change the
// value, Enter confirms, ESC cancels. Buttons: B / PWR change it, A confirms.
static void menuEditLoop(MENU menu[], int size) {
	const MenuControl* c = menuEditControl;
	if (c == nullptr) {
		menuEditing = false;
		return;
	}

	if (isKbEscPressed()) {
		if (c->live && c->preview != nullptr) c->preview(c, menuEditOriginal);
		menuEditing = false;
		menuEditControl = nullptr;
		drawMenu(menu, size);
		return;
	}
	if (isBtnAWasPressed() || isKbEnterPressed()) {
		c->commit(c, menuEditValue);
		menuEditing = false;
		menuEditControl = nullptr;
		drawMenu(menu, size);
		return;
	}
	int dir = 0;
	if (isBtnBWasPressed() || isKbRightPressed() || isKbDownPressed() || isWebControlDownWasPressed()) dir = 1;
	if (isBtnPWRWasPressed() || isKbLeftPressed() || isKbUpPressed() || isWebControlUpWasPressed()) dir = -1;
	if (dir != 0) {
		menuEditValue = c->next(c, menuEditValue, dir);
		if (c->live && c->preview != nullptr) c->preview(c, menuEditValue);
		drawMenu(menu, size);
	}
	if (isWebDataRequested()) {
		webData = generateWebData("menu", generateMenuString(menu, size));
	}
}

void menuLoop(MENU menu[], int size) {
	// A control is being edited: the menu navigation below is suspended.
	if (menuEditing) {
		menuEditLoop(menu, size);
		return;
	}
	// ESC returns to this menu's parent (the "Back" item at index 0).
	if (isKbEscPressed()) {
		if (process == PID::MAIN_MENU) return; // root menu has no parent
		changeProcess(menu[0].command);
		return;
	}
	if (isBtnBWasPressed() || isKbDownPressed() || isWebControlDownWasPressed()) {
		cursor++;
		drawMenu(menu, size);
	}
	if (isBtnAWasPressed() || isKbEnterPressed()) {
		const MenuControl* control = menu[cursor].control;
		if (control != nullptr && control->type == MenuControlType::TOGGLE) {
			int v = control->next(control, control->get(control), 1);
			control->commit(control, v);
			drawMenu(menu, size);
			return;
		} else if (control != nullptr) {
			// RANGE / LIST: start inline editing
			menuEditing = true;
			menuEditControl = control;
			menuEditValue = menuEditOriginal = control->get(control);
			drawMenu(menu, size);
			return;
		} else {
			// plain item (default behavior)
			changeProcess(menu[cursor].command);
			return;
		}
	}
	if (isBtnPWRWasPressed() || isKbUpPressed() || isWebControlUpWasPressed()) {
		cursor--;
		drawMenu(menu, size);
	}
	if (isWebDataRequested()) {
		webData = generateWebData("menu", generateMenuString(menu, size));
	}
}