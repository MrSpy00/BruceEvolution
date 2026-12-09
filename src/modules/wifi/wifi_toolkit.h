#pragma once

#if !defined(LITE_VERSION)

#include <Arduino.h>

// WiFi assessment toolkit: the capabilities that were missing next to the
// existing deauther (attacks) and sniffer (capture).
//
// Everything here reports measured facts: a capture is only offered as
// hashcat-ready when the four-way handshake was actually observed, and a
// detection only fires when the frame was seen on air.
void wifiToolkitMenu();

// Headless report used by the serial CLI and by the on-device screens.
// what: airspace | recon | probe | dhcp | eapol | csa | hashcat
String wifiToolkitReport(const String &what, uint32_t seconds);

// Frame-builder self-check. Declared here so the report can call it before the
// builders themselves are defined.
String tkFrameSelfTest();

// Individual entry points, also callable from other menus.
void wifiAirspaceMonitor();   // deauth fingerprinting, evil twin, karma detection
void wifiReconScan();         // ARP/mDNS/NetBIOS/SSH/HTTP banner/SNMP discovery
void wifiHashcatExport();     // .pcap -> hashcat -m 22000 (.hc22000)
void wifiProbeFlood();        // probe request flood against selected SSIDs
void wifiWpa3Audit();         // WPA3/SAE + PMF policy check per AP
void wifiDhcpStarvation();    // DHCP pool exhaustion against a target AP
void wifiEapolLogoff();       // EAPOL logoff frame test
void wifiChannelSwitchAtk();  // channel switch announcement injection
void wifiGtkAbuse();          // group key handshake / client isolation probe

#endif
