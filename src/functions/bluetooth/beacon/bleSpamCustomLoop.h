// PID::BT_BEACON_SPAM_CUSTOM

static bool bleSpamCustomEditDone = false;

void bluetoothBeaconSpamCustomLoop() {
	if (isSetup()) {
		bleSpamCustomEditDone = false;
		kbReset();
		drawKeyboardUi();
		updateTimer();
	}

	if (!bleSpamCustomEditDone) {
		keyboardLoop(
			[]() {
				// onExit — discard, return to the beacon spam menu
				bleSpamCustomEditDone = true;
				kbEnd();
				DISP.clear();
				changeProcess(PID::BT_BEACON_SPAM);
			},
			[](const char* buf) {
				// onEnter — spam the typed name (or go back if empty)
				bleSpamCustomEditDone = true;
				kbEnd();
				if (strlen(buf) == 0) {
					DISP.clear();
					changeProcess(PID::BT_BEACON_SPAM);
					return;
				}
				bleSpamLoadCustom(buf);
			},
			nullptr
		);
		return;
	}

	bleSpamSend("Custom spam");

	if (checkExit()) {
		bleSpamCleanup();
	}
}
