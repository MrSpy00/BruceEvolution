#include "modules/wifi/wifite.h"
#include "WifiMenu.h"
#include "core/display.h"
#include "core/settings.h"
#include "core/utils.h"
#include "core/wifi/webInterface.h"
#include "core/wifi/wg.h"
#include "core/wifi/wifi_common.h"
#include "core/wifi/wifi_mac.h"
#include "modules/ethernet/ARPScanner.h"
#include "modules/wifi/ap_info.h"
#include "modules/wifi/clients.h"
#include "modules/wifi/evil_portal.h"
#include "modules/wifi/sdr.h"
#include "modules/wifi/karma_attack.h"
#include "modules/wifi/netcut.h"
#include "modules/wifi/responder.h"
#include "modules/wifi/scan_hosts.h"
#include "modules/wifi/sniffer.h"
#include "modules/wifi/wifi_atks.h"
#include "modules/wifi/wifi_toolkit.h"

#ifndef LITE_VERSION
#include "modules/pwnagotchi/pwnagotchi.h"
#include "modules/wifi/channel_analyzer.h"
#if defined(CONFIG_IDF_TARGET_ESP32C5)
#include "modules/wifi/dual_band_analyzer.h"
#endif
#include "modules/wifi/jam_detect.h"
#include "modules/wifi/wifi_recover.h"
#endif

// #include "modules/reverseShell/reverseShell.h"
//  Developed by Fourier (github.com/9dl)
//  Use BruceC2 to interact with the reverse shell server
//  BruceC2: https://github.com/9dl/Bruce-C2
//  To use BruceC2:
//  1. Start Reverse Shell Mode in Bruce
//  2. Start BruceC2 and wait.
//  3. Visit 192.168.4.1 in your browser to access the web interface for shell executing.

// 32bit: https://github.com/9dl/Bruce-C2/releases/download/v1.0/BruceC2_windows_386.exe
// 64bit: https://github.com/9dl/Bruce-C2/releases/download/v1.0/BruceC2_windows_amd64.exe
#include "modules/wifi/socks4_proxy.h"
#include "modules/wifi/tcp_utils.h"

// global toggle - controls whether scanNetworks includes hidden SSIDs
bool showHiddenNetworks = false;

void WifiMenu::optionsMenu() {
    while (true) {
        returnToMenu = false;
        std::vector<Option> localOptions;
        if (!WiFi.isConnected() && !WiFi.AP.started()) {
            localOptions = {
                {"Connect to Wifi", lambdaHelper(wifiConnectMenu, WIFI_STA)},
                {"Start WiFi AP",
                 [=]() {
                     wifiConnectMenu(WIFI_AP);
                     displayInfo("pwd: " + bruceConfig.wifiAp.pwd, true);
                 }},
            };
        }
        if (WiFi.getMode() != WIFI_MODE_NULL) { localOptions.push_back({"Turn Off WiFi", wifiDisconnect}); }
        if (WiFi.getMode() & WIFI_MODE_STA && WiFi.isConnected()) {
            localOptions.push_back({"AP info", displayAPInfo});
        }
        localOptions.push_back({"Wifi Atks", wifi_atk_menu});
        localOptions.push_back({"Evil Portal", [=]() { EvilPortal(); }});
        localOptions.push_back({"NetCut", [=]() { netcutMenu(); }});
#ifndef LITE_VERSION
        localOptions.push_back({"WiFi Toolkit", wifiToolkitMenu});
        localOptions.push_back({"Listen TCP", listenTcpPort});
        localOptions.push_back({"Client TCP", clientTCP});
        localOptions.push_back({"SOCKS4 Proxy", []() { socks4Proxy(1080); }});
        localOptions.push_back({"TelNET", telnet_setup});
        localOptions.push_back({"SSH", lambdaHelper(ssh_setup, String(""))});
        localOptions.push_back({"Sniffer", sniffer_setup});
        localOptions.push_back({"Channel Analyzer", channel_analyzer_setup});
#if defined(CONFIG_IDF_TARGET_ESP32C5)
        localOptions.push_back({"Dual Band Analyzer", dual_band_analyzer_setup});
#endif
        localOptions.push_back({"Jam Detect", jam_detect_setup});
#if defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(BRUCE_NO_SDR_JAMMER)
        localOptions.push_back({"SDR", sdr_menu});
#endif
        localOptions.push_back(
            {"Scan Hosts",
             [=]() {
                 bool doScan = true;
                 if (!WiFi.isConnected()) doScan = wifiConnectMenu();

                 if (doScan) {
                     esp_netif_t *esp_netinterface = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
                     if (esp_netinterface == nullptr) {
                         Serial.println("Failed to get netif handle");
                         return;
                     }
                     ARPScanner{esp_netinterface};
                 }
             }}
        );
        localOptions.push_back({"Wireguard", wg_setup});
        localOptions.push_back({"Responder", responder});
        localOptions.push_back({"Brucegotchi", brucegotchi_start});
#if defined(CONFIG_IDF_TARGET_ESP32S3)
        localOptions.push_back({"WiFite", wifite_menu});
#endif
        localOptions.push_back({"WiFi Pass Recovery", wifi_recover_menu});
#endif

        localOptions.push_back({"Config", [this]() { configMenu(); }});
        localOptions.push_back({"Main Menu", backToMenu});

        int selected = loopOptions(localOptions, MENU_TYPE_SUBMENU, "WiFi");
        if (selected == -1 || selected == (int)localOptions.size() - 1 || returnToMenu) {
            returnToMenu = false;
            return;
        }
    }
}

void WifiMenu::configMenu() {
    while (true) {
        std::vector<Option> wifiOptions;

        wifiOptions.push_back({"Change MAC", wifiMACMenu});
        wifiOptions.push_back({"Add Evil Wifi", addEvilWifiMenu});
        wifiOptions.push_back({"Remove Evil Wifi", removeEvilWifiMenu});
        wifiOptions.push_back(
            {bruceConfig.TerminalLog ? "SSH/Telnet Log OFF" : "SSH/Telnet Log ON",
             []() { bruceConfig.setTerminalLog(!bruceConfig.TerminalLog); }}
        );

        wifiOptions.push_back(
            {"Evil Wifi Settings",
             []() {
                 while (true) {
                     std::vector<Option> evilOptions = {
                         {"Set Gateway IP", setEvilGatewayIp},
                         {"Password Mode", setEvilPasswordMode},
                         {"Rename /creds", setEvilEndpointCreds},
                         {"Allow /creds access", setEvilAllowGetCreds},
                         {"Rename /ssid", setEvilEndpointSsid},
                         {"Allow /ssid access", setEvilAllowSetSsid},
                         {"Display endpoints", setEvilAllowEndpointDisplay},
                         {"Back", []() {}},
                     };
                     int sub = loopOptions(evilOptions, MENU_TYPE_SUBMENU, "Evil Wifi Settings");
                     if (sub == -1 || sub == (int)evilOptions.size() - 1 || returnToMenu) { return; }
                 }
             }}
        );

        String hidden__wifi_option = String("Hidden Networks:") + (showHiddenNetworks ? "ON" : "OFF");
        Option opt(hidden__wifi_option.c_str(), []() {
            showHiddenNetworks = !showHiddenNetworks;
            displayInfo(String("Hidden Networks:") + (showHiddenNetworks ? "ON" : "OFF"), true);
        });
        wifiOptions.push_back(opt);
        wifiOptions.push_back({"Back", []() {}});

        int selected = loopOptions(wifiOptions, MENU_TYPE_SUBMENU, "WiFi Config");
        if (selected == -1 || selected == (int)wifiOptions.size() - 1 || returnToMenu) { return; }
    }
}

void WifiMenu::drawIcon(float scale) {
    clearIconArea();
    int deltaY = scale * 20;
    int radius = scale * 6;

    tft.fillCircle(iconCenterX, iconCenterY + deltaY, radius, bruceConfig.priColor);
    tft.drawArc(
        iconCenterX,
        iconCenterY + deltaY,
        deltaY + radius,
        deltaY,
        130,
        230,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
    tft.drawArc(
        iconCenterX,
        iconCenterY + deltaY,
        2 * deltaY + radius,
        2 * deltaY,
        130,
        230,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
}
