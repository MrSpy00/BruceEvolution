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

# if __has_include(<NimBLEExtAdvertising.h>)
    BLEScanResults results = scan->getResults((uint32_t)seconds * 1000, false);
# else
    BLEScanResults results = scan->start((uint32_t)seconds, false);
# endif

    int count = results.getCount();
    out->printf("[BLE] %d device(s)\n", count);

    int unnamed = 0;
    for (int i = 0; i < count; i++) {
        const NimBLEAdvertisedDevice *dev = results.getDevice(i);
        String label = bleAdvertisementLabel(dev, false);
        out->printf(
            "[BLE] %s | %s | type=%u | rssi=%d\n",
            (label.length() ? label : String("<no name>")).c_str(),
            dev->getAddress().toString().c_str(), (unsigned)dev->getAddressType(), dev->getRSSI()
        );

        // Only a few GATT reads: each one is a short connection and the point
        // is to prove the resolver works, not to slow the scan down.
        if (!label.length() && unnamed < 3) {
            String name, model, vendor;
            if (bleResolveGattIdentity(dev->getAddress(), name, model, vendor)) {
                out->printf(
                    "[BLE-GATT] %s -> name=%s model=%s vendor=%s\n",
                    dev->getAddress().toString().c_str(), name.c_str(), model.c_str(), vendor.c_str()
                );
            } else {
                out->printf(
                    "[BLE-GATT] %s -> no readable identity\n", dev->getAddress().toString().c_str()
                );
            }
            unnamed++;
        }
    }

    scan->clearResults();
    scan->stop();
    // Let the controller finish tearing the scan down before connecting for
    // GATT, otherwise the same device resolves on one run and not the next.
    vTaskDelay(pdMS_TO_TICKS(120));
    // Restore the caller's world: the diagnostic did not own this stack, so it
    // must not leave a controller allocated that the next feature has to fight.
    if (!wasInitialized) {
        // GATT identity reads leave a disconnect pending; stopping the host in
        // the same tick prints "ble_hs_stop: failed to terminate connection".
        vTaskDelay(pdMS_TO_TICKS(150));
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
