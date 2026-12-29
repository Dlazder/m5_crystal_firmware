// PID::WIFI_BEACON_SPAM_RICKROLL

void wifiBeaconSpamRickrollLoop() {
	if (isSetup()) {
		beaconSpamLoadRickroll();
	}

	beaconSpamSend("Rickroll spam");

	if (checkExit()) {
		WiFi.softAPdisconnect(false);
	}
}
