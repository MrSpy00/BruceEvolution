#include "ble_common.h"
#include "ble_names.h"
#include <algorithm>
#include "core/mykeyboard.h"
#include "core/radio_mem.h"
#include "core/ram_profile.h"
#include "core/utils.h"
#include "core/wifi/wifi_common.h"
#include "esp_mac.h"
#include "modules/badusb_ble/ducky_typer.h"
#if !defined(LITE_VERSION)
#include "BLE_Suite.h"
#endif

#define SERVICE_UUID "1bc68b2a-f3e3-11e9-81b4-2a2ae2dbcce4"
#define CHARACTERISTIC_RX_UUID "1bc68da0-f3e3-11e9-81b4-2a2ae2dbcce4"
#define CHARACTERISTIC_TX_UUID "1bc68efe-f3e3-11e9-81b4-2a2ae2dbcce4"

BLEScan *pBLEScan = nullptr;
int scanTime = SCANTIME;

bool bleNotifyRetry(NimBLECharacteristic *chr, const uint8_t *value, size_t length, uint8_t retries) {
    if (chr == nullptr) return false;
    if (chr->notify(value, length)) return true;
    for (uint8_t i = 0; i < retries; i++) {
        vTaskDelay(1);
        if (chr->notify(value, length)) return true;
    }
    return false;
}

bool bleNotifyRetry(NimBLECharacteristic *chr, uint8_t retries) {
    if (chr == nullptr) return false;
    if (chr->notify()) return true;
    for (uint8_t i = 0; i < retries; i++) {
        vTaskDelay(1);
        if (chr->notify()) return true;
    }
    return false;
}

#define ENDIAN_CHANGE_U16(x) ((((x) & 0xFF00) >> 8) + (((x) & 0xFF) << 8))

BLEServer *pServer = NULL;
BLEService *pService = NULL;
BLECharacteristic *pTxCharacteristic;
BLECharacteristic *pRxCharacteristic;
bool bleDataTransferEnabled = false;

bool deviceConnected = false;
bool oldDeviceConnected = false;

class MyServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer *pServer) { deviceConnected = true; };

    void onDisconnect(BLEServer *pServer) { deviceConnected = false; }
};

class MyCallbacks : public BLECharacteristicCallbacks {
    NimBLEAttValue data;
    void onWrite(NimBLECharacteristic *pCharacteristic) { data = pCharacteristic->getValue(); }
};

uint8_t sta_mac[6];
char strID[18];
char strAddl[200];

void ble_info(const String &name, const String &address, const String &signal) {
    drawMainBorder();
    tft.setTextColor(bruceConfig.priColor);
    int rowStep = LH * FP + 10;
    int row1Y = BORDER_PAD_Y + FM * LH + 4;
    tft.drawCentreString("-=Information=-", tftWidth / 2, BORDER_PAD_Y, SMOOTH_FONT);
    tft.drawString("Name: " + name, BORDER_PAD_X, row1Y);
    tft.drawString("Adresse: " + address, BORDER_PAD_X, row1Y + rowStep);
    tft.drawString("Signal: " + String(signal) + " dBm", BORDER_PAD_X, row1Y + 2 * rowStep);
    tft.drawCentreString(
        "   Press " + String(BTN_ALIAS) + " to act", tftWidth / 2, tftHeight - BORDER_PAD_X - LH * FP, 1
    );

    delay(300);
    while (!check(SelPress) && !check(EscPress)) { vTaskDelay(pdMS_TO_TICKS(10)); }
    returnToMenu = true;
}

class AdvertisedDeviceCallbacks : public NimBLEScanCallbacks {};

static AdvertisedDeviceCallbacks g_scanCallbacks;

static bool is_ble_inited = false;

void stopBLEStack() {
    // pBLEScan is a raw pointer into the NimBLE host. deinitBLE() frees it, so
    // dereferencing it after any BLE Suite attack is a use-after-free; the guard
    // must check the live host state, not just the pointer.
    if (pBLEScan && (BLEDevice::isInitialized() || is_ble_inited)) {
        pBLEScan->stop();
        pBLEScan->clearResults();
    }
    pBLEScan = nullptr;

    if (is_ble_inited || BLEDevice::isInitialized()) {
#if !defined(LITE_VERSION)
        if (BLEStateManager::isBLEActive() || BLEStateManager::getActiveClientCount() > 0) {
            BLEStateManager::deinitBLE(true);
        } else
#endif
        {
            radioSafeBleDeinit();
        }
    }

    pServer = nullptr;
    pService = nullptr;
    pTxCharacteristic = nullptr;
    pRxCharacteristic = nullptr;
    // The stack is gone, so NimBLE's internal scan object is freed too. Leaving
    // the global non-null hands a dangling pointer to the next ble_scan() call.
    pBLEScan = nullptr;
    deviceConnected = false;
    oldDeviceConnected = false;
    bleDataTransferEnabled = false;
    is_ble_inited = false;
    BLEConnected = false;
#if !defined(LITE_VERSION)
    if (hid_ble) {
        delete hid_ble;
        hid_ble = nullptr;
    }
#endif
}

bool ble_scan_setup() {
    if (FORCE_RADIO_TEARDOWN_ON_SWITCH) {
        if (WiFi.getMode() != WIFI_MODE_NULL || wifiConnected) {
            wifiDisconnect();
            delay(200);
        }

        stopBLEStack();
        delay(100);
    }

    RAM_LOG("ble-scan pre-init");

    // FIX: Always try to init - if already init'd, it's a no-op
    if (!radioHasMemForBle() || !radioSafeBleInit("")) {
        displayError(radioLowRamError("Low RAM: free WiFi/SD"), true);
        returnToMenu = true;
        return false;
    }

    is_ble_inited = true;

    RAM_LOG("ble-scan post-init");
    pBLEScan = BLEDevice::getScan();
    if (!pBLEScan) {
        displayError("Failed to get scan object", true);
        return false;
    }

    pBLEScan->setScanCallbacks(&g_scanCallbacks);
    pBLEScan->setActiveScan(true);
    pBLEScan->setInterval(SCAN_INT);
    pBLEScan->setWindow(SCAN_WINDOW);
    pBLEScan->setDuplicateFilter(false);
    pBLEScan->setMaxResults(0xFF);

    esp_read_mac(sta_mac, ESP_MAC_BT);

    sprintf(
        strID,
        "%02X:%02X:%02X:%02X:%02X:%02X",
        sta_mac[0],
        sta_mac[1],
        sta_mac[2],
        sta_mac[3],
        sta_mac[4],
        sta_mac[5]
    );
    vTaskDelay(100 / portTICK_PERIOD_MS);
    return true;
}

void ble_scan() {
    options = {};
    options.reserve(MAX_DISPLAY_DEVICES);

    bool bleWasActiveBefore = BLEConnected || (BLEDevice::getServer() != nullptr);
#if !defined(LITE_VERSION)
    bleWasActiveBefore =
        bleWasActiveBefore || BLEStateManager::isBLEActive() || BLEStateManager::getActiveClientCount() > 0;
#endif

    if (!ble_scan_setup() || pBLEScan == nullptr) {
        displayError("Failed to init BLE scan");
        return;
    }

    pBLEScan->clearResults();

    int window = scanTime;
    if (window < 4) window = 4;

    drawMainBorderWithTitle("BLE Scan");
    tft.setTextSize(FP);

    try {
        // Active scan keeps the controller listening through its full window, so
        // every advertiser in range is caught instead of only the strongest few.
        if (!pBLEScan->start(window * 1000, false)) {
            displayError("BLE scan failed to start");
            return;
        }

        uint32_t started = millis();
        uint32_t lastPaint = 0;
        while (pBLEScan->isScanning()) {
            // Repaint on a short cadence and show tenths: a whole-second
            // countdown looks frozen because the number only moves once a
            // second while the device list climbs underneath it.
            if (millis() - lastPaint > 100) {
                lastPaint = millis();
                uint32_t elapsed = millis() - started;
                uint32_t total = (uint32_t)window * 1000;
                uint32_t leftMs = (elapsed < total) ? (total - elapsed) : 0;
                int found = (int)pBLEScan->getResults().getCount();
                String line = String("Scanning ") + String(leftMs / 1000) + "." +
                              String((leftMs % 1000) / 100) + "s left - " + String(found) + " found";
                tft.fillRect(8, 30, tftWidth - 16, 12, bruceConfig.bgColor);
                tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                tft.drawString(line, 8, 30, 1);
            }
            if (check(EscPress)) { pBLEScan->stop(); break; }
            vTaskDelay(pdMS_TO_TICKS(50));
        }

        if (pBLEScan->isScanning()) pBLEScan->stop();
        // Let the BLE controller finish scan teardown before opening any GATT connection.
        vTaskDelay(pdMS_TO_TICKS(120));

        BLEScanResults foundDevices = pBLEScan->getResults();
        int deviceCount = foundDevices.getCount();
        int maxToProcess = min(deviceCount, MAX_DISPLAY_DEVICES);

        struct ScanRow {
            String name;   // resolved identity (may stay empty)
            String label;  // cheap advertised descriptor, always displayable
            String address;
            String signal;
            int rssi;
            uint8_t addrType;
            NimBLEAddress addr;
        };
        std::vector<ScanRow> rows;
        rows.reserve(maxToProcess);

        for (int i = 0; i < maxToProcess; i++) {
            const NimBLEAdvertisedDevice *advertisedDevice = foundDevices.getDevice(i);
            if (!advertisedDevice) continue;

            ScanRow row;
            row.addr = advertisedDevice->getAddress();
            row.name = bleAdvertisementLabel(advertisedDevice, false);
            row.label = bleAdvertisementLabel(advertisedDevice, true);
            row.address = String(row.addr.toString().c_str());
            row.rssi = advertisedDevice->getRSSI();
            if (row.rssi == 0) row.rssi = -100;
            row.signal = String(row.rssi);
            row.addrType = advertisedDevice->getAddressType();
            rows.push_back(std::move(row));
        }

        // Prioritize GATT lookups for the strongest nearby unnamed devices rather than
        // wasting connection retries on weak out-of-range beacons.
        std::vector<size_t> unnamedIdx;
        for (size_t i = 0; i < rows.size(); i++) {
            if (rows[i].name.isEmpty() && rows[i].rssi > -92) unnamedIdx.push_back(i);
        }
        std::sort(unnamedIdx.begin(), unnamedIdx.end(), [&](size_t a, size_t b) {
            return rows[a].rssi > rows[b].rssi;
        });

        int gattLookups = 0;
        const int maxGatt = min((int)unnamedIdx.size(), 8);
        if (maxGatt > 0 && heap_caps_get_free_size(MALLOC_CAP_DEFAULT) > 20000) {
            for (int k = 0; k < maxGatt; k++) {
                if (check(EscPress)) break;
                size_t idx = unnamedIdx[k];
                gattLookups++;

                String msg = String("Resolving names ") + gattLookups + "/" + maxGatt + "...";
                tft.fillRect(8, 30, tftWidth - 16, 12, bruceConfig.bgColor);
                tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                tft.drawString(msg, 8, 30, 1);

                String gName, gModel, gVendor;
                if (bleResolveGattIdentity(rows[idx].addr, gName, gModel, gVendor)) {
                    if (!gName.length()) gName = gModel;
                    if (!gName.length() && gVendor.length()) gName = gVendor + " device";
                    if (gName.length()) rows[idx].name = gName;
                }
            }
            vTaskDelay(pdMS_TO_TICKS(120));
        }

        // Sort menu highest RSSI first so nearest devices sit at the top.
        std::sort(rows.begin(), rows.end(), [](const ScanRow &a, const ScanRow &b) {
            return a.rssi > b.rssi;
        });

        for (size_t i = 0; i < rows.size() && options.size() < MAX_DISPLAY_DEVICES; i++) {
            // Prefer the GATT identity; otherwise show the advertised descriptor
            // with the last two MAC octets so identical models stay distinct.
            String bt_name = rows[i].name;
            if (bt_name.isEmpty()) bt_name = rows[i].label;
            if (bt_name.isEmpty()) bt_name = "BLE device";
            if (bleLabelIsGeneric(bt_name)) bt_name += " [" + bleShortMacTail(rows[i].address) + "]";
            String bt_address = rows[i].address;
            String bt_signal = rows[i].signal;
            String bt_title = bt_name + " (" + bt_signal + "dBm)";

            options.emplace_back(bt_title.c_str(), [=]() { ble_info(bt_name, bt_address, bt_signal); });
        }

        // A header row, not a selectable action: loopOptions() invokes the
        // chosen Option's std::function, and an empty one aborts the device with
        // std::bad_function_call. Use a no-op so the row is merely inert.
        if (deviceCount > MAX_DISPLAY_DEVICES) { options.emplace_back("... and more devices", []() {}); }
    } catch (...) {
        displayError("BLE scan error");
        pBLEScan->clearResults();
        return;
    }

    if (pBLEScan) { pBLEScan->stop(); }

    if (!bleWasActiveBefore) {
#if !defined(LITE_VERSION)
        if (!BLEStateManager::isBLEActive()) { stopBLEStack(); }
#else
        stopBLEStack();
#endif
    }

    if (!options.empty()) {
        addOptionToMainMenu();
        loopOptions(options);
        options.clear();
    } else {
        displayError("No devices found");
        delay(1000);
    }
}

bool initBLEServer() {
    uint64_t chipid = ESP.getEfuseMac();
    String blename = "Bruce-" + String((uint8_t)(chipid >> 32), HEX);

    if (!is_ble_inited) {
        if (!radioHasMemForBle() || !radioSafeBleInit(blename.c_str())) {
            displayError(radioLowRamError("Low RAM: free WiFi/SD"), true);
            return false;
        }
        is_ble_inited = true;
    }

    pServer = BLEDevice::createServer();
    if (!pServer) {
        displayError("Failed to create BLE server");
        return false;
    }

    pServer->setCallbacks(new MyServerCallbacks());
    pService = pServer->createService(SERVICE_UUID);
    if (!pService) {
        displayError("Failed to create BLE service");
        return false;
    }

    pTxCharacteristic = pService->createCharacteristic(CHARACTERISTIC_RX_UUID, NIMBLE_PROPERTY::NOTIFY);
    if (!pTxCharacteristic) {
        displayError("Failed to create TX characteristic");
        return false;
    }

    pTxCharacteristic->addDescriptor(new NimBLE2904());
    pRxCharacteristic = pService->createCharacteristic(
        CHARACTERISTIC_TX_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR
    );
    if (!pRxCharacteristic) {
        displayError("Failed to create RX characteristic");
        return false;
    }
    pRxCharacteristic->setCallbacks(new MyCallbacks());

    return true;
}

void disPlayBLESend() {
    uint8_t senddata[2] = {0};
    tft.fillScreen(bruceConfig.bgColor);
    drawMainBorder();
    tft.setTextSize(FP);
    int contentY = STATUS_BAR_HEIGHT - 4;
    int contentH = tftHeight - contentY - 10;
    int textX = BORDER_PAD_X + 2;
    int rowStep = FM * LH + 9;
    int row1Y = contentY + FM * LH + 8;

    if (!pServer) {
        if (!initBLEServer()) {
            displayError("Failed to init BLE server");
            return;
        }
    }

    if (!pServer->getAdvertising()->start()) {
        // A refused start leaves the screen animating a beacon that is not on
        // air, and BLEConnected=true then makes every later module believe the
        // stack is healthy.
        displayError("BLE Send: advertising failed");
        return;
    }

    uint64_t chipid = ESP.getEfuseMac();
    String blename = "Bruce-" + String((uint8_t)(chipid >> 32), HEX);

    BLEConnected = true;

    bool wasConnected = false;
    bool first_run = true;
    while (!check(EscPress)) {
        if (deviceConnected) {
            if (!wasConnected) {
                tft.fillRect(BORDER_PAD_X, contentY, tftWidth - 2 * BORDER_PAD_X, contentH, TFT_BLACK);
                drawBLE_beacon(180, contentY + 2, TFT_BLUE);
                tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                tft.setTextSize(FM);
                tft.setCursor(textX, row1Y);
                tft.printf("BLE Send\n");
                tft.setTextSize(FM);
            }
            tft.fillRect(BORDER_PAD_X, row1Y + 2 * rowStep, tftWidth - 2 * BORDER_PAD_X, LH * FM + 12, TFT_BLACK);
            tft.setCursor(textX, row1Y + 2 * rowStep);
            if (senddata[0] % 4 == 0) {
                tft.printf("0x%02X>    ", senddata[0]);
            } else if (senddata[0] % 4 == 1) {
                tft.printf("0x%02X>>   ", senddata[0]);
            } else if (senddata[0] % 4 == 2) {
                tft.printf("0x%02X >>  ", senddata[0]);
            } else if (senddata[0] % 4 == 3) {
                tft.printf("0x%02X  >  ", senddata[0]);
            }

            senddata[1]++;
            if (senddata[1] > 3) {
                senddata[1] = 0;
                senddata[0]++;
                pTxCharacteristic->setValue(senddata, 1);
                pTxCharacteristic->notify();
            }
            wasConnected = true;
        } else {
            if (wasConnected or first_run) {
                first_run = false;
                tft.fillRect(BORDER_PAD_X, contentY, tftWidth - 2 * BORDER_PAD_X, contentH, TFT_BLACK);
                tft.setTextSize(FM);
                tft.setCursor(textX, row1Y);
                tft.setTextColor(TFT_RED);
                tft.printf("BLE disconnect\n");
                tft.setCursor(textX, row1Y + rowStep);
                tft.setTextColor(tft.color565(18, 150, 219));

                tft.printf(String("Name:" + blename + "\n").c_str());
                tft.setCursor(textX, row1Y + 2 * rowStep);
                tft.printf("UUID:1bc68b2a\n");
                drawBLE_beacon(180, 40, TFT_DARKGREY);
            }
            wasConnected = false;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }

    tft.setTextColor(TFT_WHITE);
    pServer->getAdvertising()->stop();
    BLEConnected = false;
}

void ble_test() {
    printf("ble test\n");

    if (!is_ble_inited) {
        printf("Init ble server\n");
        if (!initBLEServer()) {
            displayError("Failed to init BLE server");
            return;
        }
        delay(100);
    }

    disPlayBLESend();

    if (pServer) { pServer->getAdvertising()->stop(); }
    stopBLEStack();

    printf("Quit ble test\n");
}
