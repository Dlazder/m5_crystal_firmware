// PID::BT_BEACON_SPAM_RANDOM

void bluetoothBeaconSpamRandomLoop() {
	if (isSetup()) {
		bleSpamLoadRandom();
	}

	bleSpamSend("BLE beacon spam");

	if (checkExit()) {
		bleSpamCleanup();
	}
}
