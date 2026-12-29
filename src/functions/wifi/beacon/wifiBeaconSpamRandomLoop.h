// PID::WIFI_BEACON_SPAM_RANDOM

void wifiBeaconSpamRandomLoop() {
	if (isSetup()) {
		beaconSpamLoadRandom();
	}

	beaconSpamSend("Beacon spam");

	if (checkExit()) {
		WiFi.softAPdisconnect(false);
	}
}
