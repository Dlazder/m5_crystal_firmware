// PID::LAN_SCANNER_PORTS

#include <cstdint>
#define LAN_SCANNER_WELL_KNOWN_PORTS 1024
#define LAN_SCANNER_MAX_OPEN_PORTS 64
#define LAN_SCANNER_PORT_TIMEOUT_MS 120
// Worst case (a host that silently drops everything): 1117 * 120 ms ~= 134 s.
#define LAN_SCANNER_PORTS_TIMEOUT_MS 180000

struct LanScannerOpenPort {
	uint16_t port;
	const char* name;
};

static const uint16_t _lanScannerHighPorts[] = {
	1025, 1080, 1194, 1433, 1521, 1720, 1723, 1755, 1883, 2000,
	2049, 2082, 2083, 2121, 2181, 2222, 2375, 2376, 2379, 2483,
	3000, 3001, 3128, 3260, 3306, 3389, 3478, 3690, 4443, 4505,
	4506, 5000, 5001, 5060, 5061, 5222, 5223, 5357, 5432, 5555,
	5601, 5672, 5800, 5900, 5984, 5985, 5986, 6000, 6379, 6443,
	6667, 7001, 7002, 8000, 8001, 8008, 8009, 8080, 8081, 8082,
	8086, 8088, 8090, 8161, 8443, 8500, 8888, 9000, 9001, 9042,
	9090, 9091, 9092, 9093, 9100, 9200, 9300, 9418, 9443, 9999,
	10000, 10001, 10250, 11211, 15672, 16992, 25565, 27017, 27018,
	27019, 32400, 50000, 50070,
};

static const int _lanScannerHighPortsCount =
	sizeof(_lanScannerHighPorts) / sizeof(_lanScannerHighPorts[0]);

static const int _lanScannerPortsCount =
	LAN_SCANNER_WELL_KNOWN_PORTS + _lanScannerHighPortsCount;

// Map the scan index to a port number: 1..1024 first, then the high list.
static uint16_t _lanScannerPortNumber(int index) {
	if (index < LAN_SCANNER_WELL_KNOWN_PORTS) return (uint16_t)(index + 1);
	return _lanScannerHighPorts[index - LAN_SCANNER_WELL_KNOWN_PORTS];
}

// Service names for the ports in the scan. Unknown ports show just the number.
static const char* _lanScannerPortName(uint16_t port) {
	switch (port) {
		case 7:     return "echo";
		case 9:     return "discard";
		case 11:    return "systat";
		case 13:    return "daytime";
		case 19:    return "chargen";
		case 20:    return "ftp-data";
		case 21:    return "ftp";
		case 22:    return "ssh";
		case 23:    return "telnet";
		case 25:    return "smtp";
		case 37:    return "time";
		case 43:    return "whois";
		case 49:    return "tacacs";
		case 53:    return "dns";
		case 70:    return "gopher";
		case 79:    return "finger";
		case 80:    return "http";
		case 81:    return "hosts2-ns";
		case 88:    return "kerberos";
		case 109:   return "pop2";
		case 110:   return "pop3";
		case 111:   return "rpcbind";
		case 113:   return "ident";
		case 119:   return "nntp";
		case 135:   return "msrpc";
		case 139:   return "netbios";
		case 143:   return "imap";
		case 177:   return "xdmcp";
		case 179:   return "bgp";
		case 199:   return "smux";
		case 220:   return "imap3";
		case 389:   return "ldap";
		case 427:   return "svrloc";
		case 443:   return "https";
		case 445:   return "smb";
		case 464:   return "kpasswd";
		case 465:   return "smtps";
		case 512:   return "exec";
		case 513:   return "login";
		case 514:   return "shell";
		case 515:   return "lpd";
		case 520:   return "efs";
		case 524:   return "ncp";
		case 525:   return "timed";
		case 530:   return "courier";
		case 540:   return "uucp";
		case 543:   return "klogin";
		case 544:   return "kshell";
		case 548:   return "afp";
		case 554:   return "rtsp";
		case 563:   return "nntps";
		case 587:   return "submission";
		case 593:   return "http-rpc";
		case 631:   return "ipp";
		case 636:   return "ldaps";
		case 639:   return "msdp";
		case 646:   return "ldp";
		case 691:   return "ms-exch";
		case 873:   return "rsync";
		case 902:   return "vmware";
		case 989:   return "ftps-data";
		case 990:   return "ftps";
		case 993:   return "imaps";
		case 995:   return "pop3s";
		case 1025:  return "nfs-or-iis";
		case 1080:  return "socks";
		case 1194:  return "openvpn";
		case 1433:  return "mssql";
		case 1521:  return "oracle";
		case 1720:  return "h323";
		case 1723:  return "pptp";
		case 1755:  return "wms";
		case 1883:  return "mqtt";
		case 2000:  return "sccp";
		case 2049:  return "nfs";
		case 2082:  return "cpanel";
		case 2083:  return "cpanel-ssl";
		case 2121:  return "ftp-alt";
		case 2181:  return "zookeeper";
		case 2222:  return "ssh-alt";
		case 2375:  return "docker";
		case 2376:  return "docker-ssl";
		case 2379:  return "etcd";
		case 2483:  return "oracle-ssl";
		case 3000:  return "node";
		case 3001:  return "node-alt";
		case 3128:  return "squid";
		case 3260:  return "iscsi";
		case 3306:  return "mysql";
		case 3389:  return "rdp";
		case 3478:  return "stun";
		case 3690:  return "svn";
		case 4443:  return "https-alt";
		case 4505:  return "salt";
		case 4506:  return "salt-return";
		case 5000:  return "upnp";
		case 5001:  return "http-alt5";
		case 5060:  return "sip";
		case 5061:  return "sips";
		case 5222:  return "xmpp";
		case 5223:  return "xmpp-client";
		case 5357:  return "wsd";
		case 5432:  return "postgres";
		case 5555:  return "adb";
		case 5601:  return "kibana";
		case 5672:  return "amqp";
		case 5800:  return "vnc-http";
		case 5900:  return "vnc";
		case 5984:  return "couchdb";
		case 5985:  return "winrm";
		case 5986:  return "winrm-ssl";
		case 6000:  return "x11";
		case 6379:  return "redis";
		case 6443:  return "k8s-api";
		case 6667:  return "irc";
		case 7001:  return "weblogic";
		case 7002:  return "weblogic-ssl";
		case 8000:  return "http-alt";
		case 8001:  return "http-alt6";
		case 8008:  return "http-alt2";
		case 8009:  return "ajp13";
		case 8080:  return "http-proxy";
		case 8081:  return "http-alt3";
		case 8082:  return "http-alt7";
		case 8086:  return "influxdb";
		case 8088:  return "http-alt8";
		case 8090:  return "http-alt9";
		case 8161:  return "activemq";
		case 8443:  return "https-alt2";
		case 8500:  return "consul";
		case 8888:  return "http-alt4";
		case 9000:  return "portainer";
		case 9001:  return "http-alt10";
		case 9042:  return "cassandra";
		case 9090:  return "prometheus";
		case 9091:  return "https-alt3";
		case 9092:  return "kafka";
		case 9093:  return "alertmanager";
		case 9100:  return "printer";
		case 9200:  return "elastic";
		case 9300:  return "elastic-node";
		case 9418:  return "git";
		case 9443:  return "https-alt4";
		case 9999:  return "abyss";
		case 10000: return "webmin";
		case 10001: return "webmin-alt";
		case 10250: return "kubelet";
		case 11211: return "memcached";
		case 15672: return "rabbitmq";
		case 16992: return "amt";
		case 25565: return "minecraft";
		case 27017: return "mongodb";
		case 27018: return "mongodb2";
		case 27019: return "mongodb3";
		case 32400: return "plex";
		case 50000: return "sap";
		case 50070: return "hadoop";
		default:    return nullptr;
	}
}

LanScannerOpenPort lanScannerOpenPorts[LAN_SCANNER_MAX_OPEN_PORTS];
int lanScannerOpenPortCount = 0;
int lanScannerPortSelectedIndex = -1;
IPAddress lanScannerPortTargetIp;

enum LanScannerPortState {
	LAN_SCANNER_PORTS_IDLE,
	LAN_SCANNER_PORTS_SCANNING,
	LAN_SCANNER_PORTS_DONE,
	LAN_SCANNER_PORTS_NO_WIFI,
};

static LanScannerPortState _lanScannerPortState = LAN_SCANNER_PORTS_IDLE;
static MENU* _lanScannerPortMenu = nullptr;
static int _lanScannerPortMenuSize = 0;
static int _lanScannerPortNext = 0;
static unsigned long _lanScannerPortsStartMs = 0;

static String _lanScannerPortLabel(uint16_t port) {
	String label(port);
	const char* name = _lanScannerPortName(port);
	if (name != nullptr) {
		label += " ";
		label += name;
	}
	return label;
}

static void _lanScannerPortsBuildMenu() {
	delete[] _lanScannerPortMenu;
	_lanScannerPortMenu = nullptr;

	_lanScannerPortMenuSize = lanScannerOpenPortCount + 2;
	_lanScannerPortMenu = new MENU[_lanScannerPortMenuSize];

	// "back" returns to the device menu, not to the host list.
	_lanScannerPortMenu[0] = {PID::LAN_SCANNER_SELECTED, L->MENU_BACK, Icons::back};
	_lanScannerPortMenu[1] = {PID::LAN_SCANNER_PORTS, L->MENU_RESCAN, Icons::find};

	for (int i = 0; i < lanScannerOpenPortCount; i++) {
		_lanScannerPortMenu[i + 2] = {
			PID::LAN_SCANNER_PORT_INFO,
			_lanScannerPortLabel(lanScannerOpenPorts[i].port),
			nullptr,
		};
	}
}

static void _lanScannerPortsDrawProgress() {
	String lines[] = {
		lanScannerPortTargetIp.toString(),
		String(_lanScannerPortNext) + "/" + String(_lanScannerPortsCount) +
			"  +" + String(lanScannerOpenPortCount),
	};
	centeredPrintRows(lines, 2, MEDIUM_TEXT, true);
	drawSpinner();
	canvas.pushSprite(0, getStatusBarHeight());
}

static void _lanScannerPortsStart() {
	delete[] _lanScannerPortMenu;
	_lanScannerPortMenu = nullptr;
	_lanScannerPortMenuSize = 0;
	lanScannerOpenPortCount = 0;
	lanScannerPortSelectedIndex = -1;
	_lanScannerPortNext = 0;

	if (lanScannerSelectedIndex >= 0 &&
			lanScannerSelectedIndex < lanScannerDeviceCount) {
		lanScannerPortTargetIp = lanScannerDevices[lanScannerSelectedIndex].ip;
	} else {
		lanScannerPortTargetIp = IPAddress(0, 0, 0, 0);
	}

	_lanScannerPortsStartMs = millis();
	_lanScannerPortState = LAN_SCANNER_PORTS_SCANNING;

	Serial.printf("[lan] ports on %s\n", lanScannerPortTargetIp.toString().c_str());
}

// Probe a single port and record it when the TCP handshake succeeds.
static void _lanScannerPortsStep() {
	uint16_t port = _lanScannerPortNumber(_lanScannerPortNext++);

	WiFiClient client;
	bool open = client.connect(lanScannerPortTargetIp, port, LAN_SCANNER_PORT_TIMEOUT_MS);
	client.stop();

	if (!open) return;
	if (lanScannerOpenPortCount >= LAN_SCANNER_MAX_OPEN_PORTS) return;

	lanScannerOpenPorts[lanScannerOpenPortCount].port = port;
	lanScannerOpenPorts[lanScannerOpenPortCount].name = _lanScannerPortName(port);
	lanScannerOpenPortCount++;
}

void lanScannerPortsLoop() {
	if (isSetup()) {
		// Returning from a port card: reopen the finished results instead of
		// scanning again.
		if (previousProcess == PID::LAN_SCANNER_PORT_INFO &&
				_lanScannerPortMenu != nullptr) {
			cursor = lanScannerPortSelectedIndex + 2;
			if (cursor < 0 || cursor >= _lanScannerPortMenuSize) cursor = 0;
			drawMenu(_lanScannerPortMenu, _lanScannerPortMenuSize);
		} else if (WiFi.status() != WL_CONNECTED) {
			_lanScannerPortState = LAN_SCANNER_PORTS_NO_WIFI;
			centeredPrint(L->TXT_WIFI_NOT_CONNECTED, MEDIUM_TEXT);
		} else {
			// Resolve the selected host before deciding whether it still exists.
			if (lanScannerSelectedIndex >= 0 &&
					lanScannerSelectedIndex < lanScannerDeviceCount) {
				lanScannerPortTargetIp = lanScannerDevices[lanScannerSelectedIndex].ip;
			} else {
				lanScannerPortTargetIp = IPAddress(0, 0, 0, 0);
			}

			if (lanScannerPortTargetIp == IPAddress(0, 0, 0, 0)) {
				_lanScannerPortState = LAN_SCANNER_PORTS_NO_WIFI;
				centeredPrint(L->TXT_NA, MEDIUM_TEXT);
			} else {
				_lanScannerPortsStart();
				_lanScannerPortsDrawProgress();
			}
		}
	}

	if (_lanScannerPortState == LAN_SCANNER_PORTS_NO_WIFI) {
		checkExit(PID::LAN_SCANNER_SELECTED);
		return;
	}

	if (_lanScannerPortState == LAN_SCANNER_PORTS_SCANNING) {
		_lanScannerPortsDrawProgress();

		bool timedOut = (millis() - _lanScannerPortsStartMs > LAN_SCANNER_PORTS_TIMEOUT_MS);

		if (timedOut || _lanScannerPortNext >= _lanScannerPortsCount) {
			_lanScannerPortState = LAN_SCANNER_PORTS_DONE;
			_lanScannerPortsBuildMenu();
			cursor = 0;
			drawMenu(_lanScannerPortMenu, _lanScannerPortMenuSize);
			Serial.printf("[lan] ports done, open: %d\n", lanScannerOpenPortCount);
			return;
		}

		_lanScannerPortsStep();

		checkExit(PID::LAN_SCANNER_SELECTED);
		return;
	}

	if (_lanScannerPortState == LAN_SCANNER_PORTS_DONE && _lanScannerPortMenu != nullptr) {
		menuLoop(_lanScannerPortMenu, _lanScannerPortMenuSize);
	}
}
