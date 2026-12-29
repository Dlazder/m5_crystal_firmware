// PID::WIFI_BEACON_SPAM_DICTIONARY

void wifiBeaconSpamDictionaryLoop() {
	if (isSetup()) {
		selectedFilePath = "";
		filePickerSetup(PID::WIFI_BEACON_SPAM);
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
			filePickerSetup(PID::WIFI_BEACON_SPAM);
			return;
		}

		beaconSpamLoadLines(lines, count);
		delete[] lines;
	}

	beaconSpamSend("Dictionary spam");

	if (checkExit()) {
		WiFi.softAPdisconnect(false);
	}
}
