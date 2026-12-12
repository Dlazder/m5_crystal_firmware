// PID::LAN_SCANNER

#include <lwip/etharp.h>
#include <lwip/ip4_addr.h>
#include <lwip/netif.h>
#include <lwip/opt.h>

#ifndef ARP_TABLE_SIZE
#define ARP_TABLE_SIZE 10
#endif

#define LAN_SCANNER_MAX_DEVICES 64
#define LAN_SCANNER_BATCH 8
#define LAN_SCANNER_BATCH_MS 200
#define LAN_SCANNER_TIMEOUT_MS 30000

struct LanScannerDevice {
	IPAddress ip;
	String mac;
	String name;
	bool nameResolved = false;
};

LanScannerDevice lanScannerDevices[LAN_SCANNER_MAX_DEVICES];
int lanScannerDeviceCount = 0;
int lanScannerSelectedIndex = -1;

enum LanScannerState {
	LAN_SCANNER_IDLE,
	LAN_SCANNER_SCANNING,
	LAN_SCANNER_DONE,
	LAN_SCANNER_NO_WIFI,
};

static LanScannerState _lanScannerState = LAN_SCANNER_IDLE;
static MENU* _lanScannerMenu = nullptr;
static int _lanScannerMenuSize = 0;
static uint32_t _lanScannerOwnIp = 0;
static uint32_t _lanScannerStartIp = 0;
static uint32_t _lanScannerNextIp = 0;
static uint32_t _lanScannerEndIp = 0;
static int _lanScannerTotal = 0;
static int _lanScannerSent = 0;
static unsigned long _lanScannerBatchTimer = 0;
static unsigned long _lanScannerScanStart = 0;

static struct netif* _lanScannerNetif() {
	if (netif_default != nullptr) return netif_default;

	// Fall back to the first up interface with an IPv4 address.
	struct netif* netif;
	NETIF_FOREACH(netif) {
		if (netif == nullptr || !netif_is_up(netif)) continue;
		if (!ip4_addr_isany_val(*netif_ip4_addr(netif))) return netif;
	}
	return nullptr;
}

static uint32_t _lanScannerIpToU32(const IPAddress& ip) {
	return ((uint32_t)ip[0] << 24) | ((uint32_t)ip[1] << 16) |
				 ((uint32_t)ip[2] << 8) | (uint32_t)ip[3];
}

static IPAddress _lanScannerU32ToIp(uint32_t value) {
	return IPAddress((value >> 24) & 0xFF, (value >> 16) & 0xFF,
									 (value >> 8) & 0xFF, value & 0xFF);
}

static void _lanScannerAddDevice(uint32_t ip, const uint8_t* mac) {
	if (lanScannerDeviceCount >= LAN_SCANNER_MAX_DEVICES) return;

	IPAddress ipAddr = _lanScannerU32ToIp(ip);
	for (int i = 0; i < lanScannerDeviceCount; i++) {
		if (lanScannerDevices[i].ip == ipAddr) return;
	}

	char macStr[18];
	snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
					 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

	lanScannerDevices[lanScannerDeviceCount].ip = ipAddr;
	lanScannerDevices[lanScannerDeviceCount].mac = String(macStr);
	// Slots are reused between scans, so drop any name resolved for a device
	// that used to occupy this index.
	lanScannerDevices[lanScannerDeviceCount].name = "";
	lanScannerDevices[lanScannerDeviceCount].nameResolved = false;
	lanScannerDeviceCount++;
}

// Copy every resolved entry from the ARP table into the device list.
static void _lanScannerHarvest() {
	struct netif* netif = _lanScannerNetif();
	if (netif == nullptr) return;

	for (size_t i = 0; i < ARP_TABLE_SIZE; i++) {
		ip4_addr_t* entryIp = nullptr;
		struct netif* entryNetif = nullptr;
		struct eth_addr* entryMac = nullptr;

		if (!etharp_get_entry(i, &entryIp, &entryNetif, &entryMac)) continue;
		if (entryIp == nullptr || entryMac == nullptr) continue;
		if (entryNetif != netif) continue;

		// Pending (unanswered) entries have an all-zero hardware address.
		bool hasMac = false;
		for (int b = 0; b < 6; b++) {
			if (entryMac->addr[b] != 0) {
				hasMac = true;
				break;
			}
		}
		if (!hasMac) continue;

		uint32_t ip = ntohl(ip4_addr_get_u32(entryIp));
		if (ip == _lanScannerOwnIp) continue;
		if (ip < _lanScannerStartIp || ip > _lanScannerEndIp) continue;

		_lanScannerAddDevice(ip, entryMac->addr);
	}
}

// Queue ARP requests for the next slice of the subnet. The ARP table only has
// ~10 slots, so it is cleared first; anything interesting was harvested above.
static void _lanScannerSendBatch() {
	struct netif* netif = _lanScannerNetif();
	if (netif != nullptr) etharp_cleanup_netif(netif);

	int sent = 0;
	while (_lanScannerNextIp <= _lanScannerEndIp && sent < LAN_SCANNER_BATCH) {
		uint32_t ip = _lanScannerNextIp++;
		_lanScannerSent++;

		if (ip == _lanScannerOwnIp) continue;
		if (netif == nullptr) continue;

		ip4_addr_t target;
		IP4_ADDR(&target,
						 (ip >> 24) & 0xFF, (ip >> 16) & 0xFF,
						 (ip >> 8) & 0xFF, ip & 0xFF);
		etharp_request(netif, &target);
		sent++;
	}
}

static void _lanScannerBuildMenu() {
	delete[] _lanScannerMenu;
	_lanScannerMenu = nullptr;

	_lanScannerMenuSize = lanScannerDeviceCount + 2;
	_lanScannerMenu = new MENU[_lanScannerMenuSize];

	_lanScannerMenu[0] = {PID::WIFI, L->MENU_BACK, Icons::back};
	_lanScannerMenu[1] = {PID::LAN_SCANNER, L->MENU_RESCAN, Icons::find};

	for (int i = 0; i < lanScannerDeviceCount; i++) {
		_lanScannerMenu[i + 2] = {
			PID::LAN_SCANNER_SELECTED,
			lanScannerDevices[i].ip.toString(),
			nullptr,
		};
	}
}

static void _lanScannerDrawProgress() {
	String lines[] = {
		L->TXT_SCANNING,
		String(_lanScannerSent) + "/" + String(_lanScannerTotal) +
			"  +" + String(lanScannerDeviceCount),
	};
	centeredPrintRows(lines, 2, MEDIUM_TEXT, true);
	drawSpinner();
	canvas.pushSprite(0, getStatusBarHeight());
}

static void _lanScannerStart() {
	delete[] _lanScannerMenu;
	_lanScannerMenu = nullptr;
	_lanScannerMenuSize = 0;
	lanScannerDeviceCount = 0;
	lanScannerSelectedIndex = -1;

	IPAddress local = WiFi.localIP();
	IPAddress mask = WiFi.subnetMask();
	_lanScannerOwnIp = _lanScannerIpToU32(local);

	uint32_t mask32 = _lanScannerIpToU32(mask);
	if (mask32 == 0) mask32 = 0xFFFFFF00; // never walk a /0 by accident

	uint32_t network = _lanScannerOwnIp & mask32;
	uint32_t broadcast = network | ~mask32;
	_lanScannerStartIp = network + 1;
	_lanScannerEndIp = broadcast - 1;

	// Guard /31, /32 and huge subnets: scan at most one /24.
	if (_lanScannerEndIp <= _lanScannerStartIp) {
		_lanScannerStartIp = _lanScannerOwnIp & 0xFFFFFF00;
		_lanScannerEndIp = _lanScannerStartIp + 253;
	}
	if (_lanScannerEndIp - _lanScannerStartIp + 1 > 254) {
		_lanScannerEndIp = _lanScannerStartIp + 253;
	}

	_lanScannerNextIp = _lanScannerStartIp;
	_lanScannerTotal = (int)(_lanScannerEndIp - _lanScannerStartIp + 1);
	_lanScannerSent = 0;
	_lanScannerBatchTimer = millis() - LAN_SCANNER_BATCH_MS;
	_lanScannerScanStart = millis();
	_lanScannerState = LAN_SCANNER_SCANNING;

	Serial.printf("[lan] subnet %s/%s\n", local.toString().c_str(),
								mask.toString().c_str());
}

void lanScannerLoop() {
	if (isSetup()) {
		// Coming back from any per-device menu: keep the results, just restore
		// the cursor to the device that was opened.
		bool fromDeviceMenu = previousProcess == PID::LAN_SCANNER_SELECTED ||
			previousProcess == PID::LAN_SCANNER_INFO ||
			previousProcess == PID::LAN_SCANNER_PORTS ||
			previousProcess == PID::LAN_SCANNER_PORT_SCAN ||
			previousProcess == PID::LAN_SCANNER_DEAUTH;
		if (_lanScannerState == LAN_SCANNER_DONE && _lanScannerMenu != nullptr &&
				fromDeviceMenu) {
			cursor = lanScannerSelectedIndex + 2;
			if (cursor < 0 || cursor >= _lanScannerMenuSize) cursor = 0;
			drawMenu(_lanScannerMenu, _lanScannerMenuSize);
		} else if (WiFi.status() != WL_CONNECTED) {
			_lanScannerState = LAN_SCANNER_NO_WIFI;
			centeredPrint(L->TXT_WIFI_NOT_CONNECTED, MEDIUM_TEXT);
		} else {
			_lanScannerStart();
			_lanScannerDrawProgress();
		}
	}

	if (_lanScannerState == LAN_SCANNER_NO_WIFI) {
		checkExit(PID::WIFI);
		return;
	}

	if (_lanScannerState == LAN_SCANNER_SCANNING) {
		// Drive the spinner every iteration, not only when a batch completes.
		_lanScannerDrawProgress();

		bool timedOut = (millis() - _lanScannerScanStart > LAN_SCANNER_TIMEOUT_MS);

		if (timedOut || millis() - _lanScannerBatchTimer >= LAN_SCANNER_BATCH_MS) {
			_lanScannerHarvest();

			if (timedOut || _lanScannerNextIp > _lanScannerEndIp) {
				_lanScannerState = LAN_SCANNER_DONE;
				_lanScannerBuildMenu();
				cursor = 0;
				drawMenu(_lanScannerMenu, _lanScannerMenuSize);
				Serial.printf("[lan] done, devices: %d\n", lanScannerDeviceCount);
				return;
			}

			_lanScannerSendBatch();
			_lanScannerBatchTimer = millis();
		}

		checkExit(PID::WIFI);
		return;
	}

	if (_lanScannerState == LAN_SCANNER_DONE && _lanScannerMenu != nullptr) {
		menuLoop(_lanScannerMenu, _lanScannerMenuSize);
	}
}
