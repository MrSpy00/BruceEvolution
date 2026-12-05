#include "evo_diag.h"

#ifdef BRUCE_EVOLUTION

#include <esp_heap_caps.h>
#include "core/radio_mem.h"

#if defined(RADIO_MEM_HAS_NIMBLE)
#include "modules/ble/ble_death.h"
#include "modules/ble/ble_names.h"
#endif

String evoDiagSummary() {
    char buf[160];
    snprintf(
        buf,
        sizeof(buf),
        "[BruceEvolution] v%s | FreeHeap=%u MaxAlloc=%u DMAFree=%u DMABlk=%u FreePSRAM=%u",
        BRUCE_VERSION,
        (unsigned)ESP.getFreeHeap(),
        (unsigned)ESP.getMaxAllocHeap(),
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_DMA),
        (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA),
        (unsigned)ESP.getFreePsram()
    );
    return String(buf);
}

void evoDiagLogBoot() { Serial.println(evoDiagSummary()); }

void evoDiagPrint(SerialDevice *out) {
    if (out) { out->println(evoDiagSummary()); }
}

void evoDiagBleScan(SerialDevice *out, int seconds) {    if (!out) return;

#if defined(RADIO_MEM_HAS_NIMBLE)
    if (seconds < 2) seconds = 2;
    if (seconds > 20) seconds = 20;

    bool wasInitialized = NimBLEDevice::isInitialized();
    if (!radioHasMemForBle() || !radioSafeBleInit("Evo-Diag")) {
        out->println("[BLE] init failed: " + radioLowRamError("low DMA"));
        return;
    }

    NimBLEScan *scan = NimBLEDevice::getScan();
    scan->setActiveScan(true);
    scan->setInterval(100);
    scan->setWindow(99);
    scan->setDuplicateFilter(false);
    scan->setMaxResults(0xFF);

#if __has_include(<NimBLEExtAdvertising.h>)
    BLEScanResults results = scan->getResults((uint32_t)seconds * 1000, false);
# else
    BLEScanResults results = scan->start((uint32_t)seconds, false);
# endif

    // Stop scan & let the controller settle BEFORE issuing GATT connects, otherwise
    // concurrent scan activity causes flaky connect failures on valid nearby devices.
    scan->stop();
    vTaskDelay(pdMS_TO_TICKS(120));

    int count = results.getCount();
    out->printf("[BLE] %d device(s)\n", count);

    struct DiagDev {
        String label;   // resolved identity, may stay empty
        String advert;  // cheap advertised descriptor, for display
        String mac;
        uint8_t type;
        int rssi;
        NimBLEAddress addr;
    };
    std::vector<DiagDev> devs;
    devs.reserve(count);
    for (int i = 0; i < count; i++) {
        const NimBLEAdvertisedDevice *dev = results.getDevice(i);
        if (!dev) continue;
        DiagDev d;
        d.addr = dev->getAddress();
        d.label = bleAdvertisementLabel(dev, false);
        d.advert = bleAdvertisementLabel(dev, true);
        d.mac = String(d.addr.toString().c_str());
        d.type = dev->getAddressType();
        d.rssi = dev->getRSSI();
        String shown = d.label.length() ? d.label : d.advert;
        out->printf(
            "[BLE] %s | %s | type=%u | rssi=%d\n",
            (shown.length() ? shown : String("<no name>")).c_str(),
            d.mac.c_str(), (unsigned)d.type, d.rssi
        );
        devs.push_back(std::move(d));
    }

    scan->clearResults();

    // Try GATT identity resolution on up to 6 strongest-RSSI devices that still
    // lack a real product name (empty or only a class descriptor).
    int unnamed = 0;
    for (int pass = 0; pass < (int)devs.size() && unnamed < 6; pass++) {
        int best = -1;
        for (int i = 0; i < (int)devs.size(); i++) {
            if (devs[i].label == "tried") continue;
            if (devs[i].label.length() && !bleLabelIsGeneric(devs[i].label)) continue;
            if (devs[i].rssi > -92) {
                if (best < 0 || devs[i].rssi > devs[best].rssi) best = i;
            }
        }
        if (best < 0) break;
        devs[best].label = "tried";
        unnamed++;

        String name, model, vendor;
        if (bleResolveGattIdentity(devs[best].addr, name, model, vendor)) {
            out->printf(
                "[BLE-GATT] %s -> name=%s model=%s vendor=%s\n",
                devs[best].mac.c_str(), name.c_str(), model.c_str(), vendor.c_str()
            );
        } else {
            out->printf(
                "[BLE-GATT] %s -> no readable identity\n", devs[best].mac.c_str()
            );
        }
    }

    // Restore the caller's world: the diagnostic did not own this stack, so it
    // must not leave a controller allocated that the next feature has to fight.
    if (!wasInitialized) {
        if (unnamed > 0) vTaskDelay(pdMS_TO_TICKS(280));
        radioSafeBleDeinit();
    }
#else
    out->println("[BLE] NimBLE not available");
#endif
}

void evoDiagBleDeath(SerialDevice *out, int mode, unsigned long durationMs) {
#if defined(LITE_VERSION)
    // BLE Suite / Death Attack is not compiled in the lite build.
    if (out) out->println("[DEATH] not available in lite build");
    return;
#else
    if (!out) return;

#if defined(RADIO_MEM_HAS_NIMBLE)
    if (mode == BLE_DEATH_SWEEP) {
        if (!bleDeathHasJammer()) {
            out->println("[DEATH] SWEEP needs an NRF24 module (not detected)");
            return;
        }
        out->println("[DEATH] SWEEP start");
        bleDeathRunHeadless(BLE_DEATH_SWEEP, {}, durationMs);
        BleDeathStats s = bleDeathGetStats();
        out->printf("[DEATH] carrier bursts=%u\n", (unsigned)s.sweepBursts);
        out->println("[DEATH] done");
        return;
    }

    // Scan first so the headless run attacks real, current advertisements.
    if (!radioHasMemForBle() || !radioSafeBleInit("Evo-Death")) {
        out->println("[DEATH] BLE init failed: " + radioLowRamError("low DMA"));
        return;
    }

    NimBLEScan *scan = NimBLEDevice::getScan();
    scan->setActiveScan(true);
    scan->setInterval(100);
    scan->setWindow(99);
    scan->setDuplicateFilter(false);
    scan->setMaxResults(0xFF);

    BLEScanResults results = scan->getResults(4000, false);

    std::vector<NimBLEAddress> targets;
    int count = results.getCount();
    for (int i = 0; i < count; i++) {
        const NimBLEAdvertisedDevice *dev = results.getDevice(i);
        if (!dev) continue;
        targets.push_back(dev->getAddress());
        if (mode != BLE_DEATH_MASS && targets.size() >= 1) break; // one target is enough
    }
    scan->clearResults();
    scan->stop();
    // Let the controller finish tearing the scan down before connecting for
    // GATT, otherwise the same device resolves on one run and not the next.
    vTaskDelay(pdMS_TO_TICKS(120));

    out->printf("[DEATH] %d target(s) from %d advertisement(s)\n", (int)targets.size(), count);
    if (targets.empty()) {
        out->println("[DEATH] no target in range");
        radioSafeBleDeinit();
        return;
    }

    bool ok = bleDeathRunHeadless((BleDeathMode)mode, targets, durationMs);
    BleDeathStats s = bleDeathGetStats();
    out->printf(
        "[DEATH] attempts=%u connected=%u drops=%u refused=%u\n",
        (unsigned)s.attempts, (unsigned)s.connects, (unsigned)s.drops, (unsigned)s.failures
    );
    out->println(ok ? "[DEATH] effect observed" : "[DEATH] no measurable effect");
    radioSafeBleDeinit();
#else
    out->println("[DEATH] NimBLE not available");
#endif
#endif // LITE_VERSION
}

#endif // BRUCE_EVOLUTION
