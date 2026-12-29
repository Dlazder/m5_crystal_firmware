// PID::BT_BEACON_SPAM_RICKROLL

void bluetoothBeaconSpamRickrollLoop() {
	if (isSetup()) {
		bleSpamLoadRickroll();
	}

	bleSpamSend("Rickroll spam");

	if (checkExit()) {
		bleSpamCleanup();
	}
}
