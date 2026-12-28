// PID::BT_BEACON_SPAM_DICTIONARY

void bluetoothBeaconSpamDictionaryLoop() {
	if (isSetup()) {
		selectedFilePath = "";
		filePickerSetup(PID::BT_BEACON_SPAM);
	}

	// File picker phase
	if (fpActive) {
		if (filePickerLoop()) return;
		if (selectedFilePath == "") return; // cancelled (changeProcess already called)

		String* lines = nullptr;
		int count = 0;
		if (!Storage::readLines(selectedFilePath, lines, count, !fpSelectedSd) || count == 0) {
			centeredPrint(L->TXT_BT_FILE_ERROR, MEDIUM_TEXT);
			selectedFilePath = "";
			filePickerSetup(PID::BT_BEACON_SPAM);
			return;
		}

		bleSpamLoadLines(lines, count);
		delete[] lines;
	}

	bleSpamSend("Dictionary spam");

	if (checkExit()) {
		bleSpamCleanup();
	}
}
