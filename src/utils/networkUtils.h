// Host-name resolution helpers for local-network devices.
//
// Several independent, best-effort methods are tried in order:
// 1. NetBIOS Node Status (NBSTAT) on UDP/137 — Windows/Samba hosts.
// 2. Reverse DNS (PTR) via the configured DNS server — works when the router
//    publishes DHCP host names in its local DNS zone.
// 3. Reverse DNS (PTR) via the gateway — many routers only answer on their
//    own resolver even when a public DNS server is configured.
// 4. LLMNR (UDP/5355) reverse query — Windows hosts.
// 5. mDNS (UDP/5353) reverse query — routers, printers, NAS, Linux hosts.

#pragma once

#include <WiFi.h>
#include <WiFiUdp.h>

#define NET_UTILS_NBSTAT_TIMEOUT_MS 300
#define NET_UTILS_DNS_TIMEOUT_MS 400
#define NET_UTILS_LLMNR_TIMEOUT_MS 300
#define NET_UTILS_MDNS_TIMEOUT_MS 300

static int _netUtilsSkipName(const uint8_t* buf, int len, int pos) {
	while (pos < len) {
		uint8_t label = buf[pos++];
		if (label == 0) return pos;
		if ((label & 0xC0) == 0xC0) return pos < len ? pos + 1 : -1;
		if (label > 63 || pos + label > len) return -1;
		pos += label;
	}
	return -1;
}

// Decode a DNS name at `pos`. Handles compression pointers and returns the
// name without the trailing dot.
static bool _netUtilsReadName(const uint8_t* buf, int len, int pos,
		char* out, int outSize) {
	int outLen = 0;
	int jumps = 0;

	while (pos < len && jumps < 16) {
		uint8_t label = buf[pos++];
		if (label == 0) break;

		if ((label & 0xC0) == 0xC0) {
			if (pos >= len) return false;
			pos = ((label & 0x3F) << 8) | buf[pos];
			jumps++;
			continue;
		}

		if (label > 63 || pos + label > len) return false;
		if (outLen + label + 2 >= outSize) return false;

		for (int i = 0; i < label; i++) out[outLen++] = (char)buf[pos++];
		out[outLen++] = '.';
	}

	if (outLen > 0 && out[outLen - 1] == '.') outLen--;
	if (outLen == 0) return false;

	out[outLen] = '\0';
	return true;
}

// Skip the question section and return a pointer to the first answer record.
static int _netUtilsFirstAnswer(const uint8_t* buf, int len, int& anCount) {
	if (len < 12) return -1;

	int qdCount = (buf[4] << 8) | buf[5];
	anCount = (buf[6] << 8) | buf[7];
	int pos = 12;

	for (int i = 0; i < qdCount; i++) {
		pos = _netUtilsSkipName(buf, len, pos);
		if (pos < 0 || pos + 4 > len) return -1;
		pos += 4;
	}

	return pos;
}

static bool _netUtilsParseNbstat(const uint8_t* buf, int len, String& name) {
	int anCount = 0;
	int pos = _netUtilsFirstAnswer(buf, len, anCount);
	if (pos < 0) return false;

	for (int i = 0; i < anCount; i++) {
		pos = _netUtilsSkipName(buf, len, pos);
		if (pos < 0 || pos + 10 > len) return false;

		uint16_t type = (buf[pos] << 8) | buf[pos + 1];
		uint16_t rdLength = (buf[pos + 8] << 8) | buf[pos + 9];
		pos += 10;

		if (pos + rdLength > len) return false;

		if (type == 0x0021 && rdLength >= 1) {
			int count = buf[pos];
			int entry = pos + 1;

			for (int j = 0; j < count && entry + 18 <= pos + rdLength; j++) {
				uint8_t suffix = buf[entry + 15];
				uint16_t flags = (buf[entry + 16] << 8) | buf[entry + 17];
				bool isGroup = (flags & 0x8000) != 0;

				if (!isGroup && (suffix == 0x00 || suffix == 0x20)) {
					char nm[16];
					memcpy(nm, &buf[entry], 15);
					nm[15] = '\0';

					int end = 14;
					while (end >= 0 && (nm[end] == ' ' || nm[end] == '\0')) end--;
					nm[end + 1] = '\0';

					if (nm[0] != '\0') {
						name = String(nm);
						return true;
					}
				}

				entry += 18;
			}
		}

		pos += rdLength;
	}

	return false;
}

static bool _netUtilsParsePtr(const uint8_t* buf, int len, String& name) {
	int anCount = 0;
	int pos = _netUtilsFirstAnswer(buf, len, anCount);
	if (pos < 0) return false;

	for (int i = 0; i < anCount; i++) {
		pos = _netUtilsSkipName(buf, len, pos);
		if (pos < 0 || pos + 10 > len) return false;

		uint16_t type = (buf[pos] << 8) | buf[pos + 1];
		uint16_t rdLength = (buf[pos + 8] << 8) | buf[pos + 9];
		pos += 10;

		if (pos + rdLength > len) return false;

		if (type == 0x000C) {
			char nm[128];
			if (_netUtilsReadName(buf, len, pos, nm, sizeof(nm))) {
				name = String(nm);
				return true;
			}
		}

		pos += rdLength;
	}

	return false;
}

static int _netUtilsBuildPtrQuery(const IPAddress& ip, uint8_t* query,
		int maxLen, uint16_t qclass) {
	if (maxLen < 64) return 0;

	int n = 0;
	query[n++] = 0xAB; query[n++] = 0xCD; // transaction id
	query[n++] = 0x01; query[n++] = 0x00; // recursion desired
	query[n++] = 0x00; query[n++] = 0x01; // questions
	query[n++] = 0x00; query[n++] = 0x00; // answers
	query[n++] = 0x00; query[n++] = 0x00; // authority
	query[n++] = 0x00; query[n++] = 0x00; // additional

	for (int i = 3; i >= 0; i--) {
		char part[4];
		int partLen = snprintf(part, sizeof(part), "%u", (unsigned)ip[i]);
		query[n++] = (uint8_t)partLen;
		for (int j = 0; j < partLen; j++) query[n++] = (uint8_t)part[j];
	}

	const char* labels[] = {"in-addr", "arpa"};
	for (int i = 0; i < 2; i++) {
		size_t len = strlen(labels[i]);
		query[n++] = (uint8_t)len;
		memcpy(&query[n], labels[i], len);
		n += len;
	}

	query[n++] = 0x00; // end of name
	query[n++] = 0x00; query[n++] = 0x0C; // PTR
	query[n++] = (uint8_t)(qclass >> 8);
	query[n++] = (uint8_t)(qclass & 0xFF);

	return n;
}

// Send a PTR query for `ip` to `dest`:`port` and wait for an answer.
static bool _netUtilsExchangePtr(const IPAddress& dest, const IPAddress& ip,
		uint16_t port, uint16_t localPort, uint16_t qclass, String& name,
		uint16_t timeoutMs) {
	uint8_t query[64];
	int n = _netUtilsBuildPtrQuery(ip, query, sizeof(query), qclass);
	if (n == 0) return false;

	WiFiUDP udp;
	if (!udp.begin(localPort)) return false;

	udp.beginPacket(dest, port);
	udp.write(query, n);
	udp.endPacket();

	uint8_t response[512];
	unsigned long start = millis();
	bool found = false;

	while (millis() - start < timeoutMs) {
		int size = udp.parsePacket();
		if (size > 0) {
			int read = udp.read(response, sizeof(response));
			if (read > 0 && _netUtilsParsePtr(response, read, name)) {
				found = true;
				break;
			}
		}
		delay(5);
	}

	udp.stop();
	return found;
}

static bool _netUtilsNbstat(const IPAddress& ip, String& name,
		uint16_t timeoutMs) {
	uint8_t query[64];
	int n = 0;

	query[n++] = 0x12; query[n++] = 0x34; // transaction id
	query[n++] = 0x00; query[n++] = 0x00; // flags
	query[n++] = 0x00; query[n++] = 0x01; // questions
	query[n++] = 0x00; query[n++] = 0x00; // answers
	query[n++] = 0x00; query[n++] = 0x00; // authority
	query[n++] = 0x00; query[n++] = 0x00; // additional

	// Wildcard name "*" padded with spaces to 16 bytes, first-level encoded.
	// The encoded name is 32 bytes long, so it needs a 0x20 label-length byte.
	query[n++] = 0x20;
	for (int i = 0; i < 16; i++) {
		uint8_t c = (i == 0) ? '*' : ' ';
		query[n++] = 'A' + (c >> 4);
		query[n++] = 'A' + (c & 0x0F);
	}
	query[n++] = 0x00; // end of name
	query[n++] = 0x00; query[n++] = 0x21; // NBSTAT
	query[n++] = 0x00; query[n++] = 0x01; // IN

	WiFiUDP udp;
	if (!udp.begin(0)) return false;

	udp.beginPacket(ip, 137);
	udp.write(query, n);
	udp.endPacket();

	uint8_t response[512];
	unsigned long start = millis();
	bool found = false;

	while (millis() - start < timeoutMs) {
		int size = udp.parsePacket();
		if (size > 0) {
			int read = udp.read(response, sizeof(response));
			if (read > 0 && _netUtilsParseNbstat(response, read, name)) {
				found = true;
				break;
			}
		}
		delay(5);
	}

	udp.stop();
	return found;
}

static bool _netUtilsReverseDns(const IPAddress& ip, const IPAddress& dns,
		String& name, uint16_t timeoutMs) {
	return _netUtilsExchangePtr(dns, ip, 53, 0, 0x0001, name, timeoutMs);
}

// Strip a trailing domain suffix ("router.lan" -> "router",
// "nas.home.arpa" -> "nas"). Host names rarely contain dots themselves.
static void _netUtilsTrimDomain(String& name) {
	int dot = name.indexOf('.');
	if (dot > 0) name = name.substring(0, dot);
}

// Last resort: read the <title> of the device's web interface. Routers, NAS
// boxes and printers almost always expose a named admin page.
static bool _netUtilsHttpTitle(const IPAddress& ip, String& name,
		uint16_t timeoutMs) {
	WiFiClient client;
	if (!client.connect(ip, 80, timeoutMs)) return false;

	client.print("GET / HTTP/1.0\r\nHost: ");
	client.print(ip.toString());
	client.print("\r\nConnection: close\r\n\r\n");

	String body;
	unsigned long start = millis();
	while (millis() - start < timeoutMs) {
		while (client.available() && body.length() < 4096) {
			body += (char)client.read();
		}
		if (body.indexOf("</title>") >= 0) break;
		if (!client.connected() && !client.available()) break;
		delay(2);
	}
	client.stop();

	int open = body.indexOf("<title");
	if (open < 0) return false;
	open = body.indexOf('>', open);
	if (open < 0) return false;
	int close = body.indexOf("</title>", open);
	if (close < 0) return false;

	String title = body.substring(open + 1, close);
	title.replace("&amp;", "&");
	title.replace("&lt;", "<");
	title.replace("&gt;", ">");
	title.replace("&quot;", "\"");
	title.replace("&#39;", "'");
	title.replace("\r", " ");
	title.replace("\n", " ");
	title.trim();

	if (title.length() == 0) return false;
	name = title.substring(0, 24);
	return true;
}

// Resolve a local IPv4 address to a human-readable name. Returns true when a
// non-empty name was found; `name` is cleared before any attempt.
bool resolveHostName(const IPAddress& ip, String& name) {
	name = "";
	if (WiFi.status() != WL_CONNECTED) return false;

	bool found = false;

	if (_netUtilsNbstat(ip, name, NET_UTILS_NBSTAT_TIMEOUT_MS)) {
		found = true;
	}

	if (!found) {
		IPAddress dns = WiFi.dnsIP();
		if (dns != IPAddress(0, 0, 0, 0)) {
			found = _netUtilsReverseDns(ip, dns, name,
					NET_UTILS_DNS_TIMEOUT_MS);
		}
	}

	if (!found) {
		IPAddress gateway = WiFi.gatewayIP();
		IPAddress dns = WiFi.dnsIP();
		if (gateway != IPAddress(0, 0, 0, 0) && gateway != dns) {
			found = _netUtilsReverseDns(ip, gateway, name,
					NET_UTILS_DNS_TIMEOUT_MS);
		}
	}

	if (!found) {
		// LLMNR: responders normally listen on 5355; a unicast query from an
		// ephemeral port is answered by Windows hosts.
		found = _netUtilsExchangePtr(ip, ip, 5355, 0, 0x0001, name,
				NET_UTILS_LLMNR_TIMEOUT_MS);
	}

	if (!found) {
		// mDNS: set the unicast-response (QU) bit in the question class.
		found = _netUtilsExchangePtr(ip, ip, 5353, 0, 0x8001, name,
				NET_UTILS_MDNS_TIMEOUT_MS);
	}

	if (found) {
		_netUtilsTrimDomain(name);
		name.trim();
	}

	if (!found) {
		found = _netUtilsHttpTitle(ip, name, 600);
	}

	Serial.printf("[net] resolve %s -> '%s'\n", ip.toString().c_str(),
			name.c_str());

	return found && name.length() > 0;
}
