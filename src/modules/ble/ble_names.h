#ifndef BLE_NAMES_H
#define BLE_NAMES_H

#include <NimBLEDevice.h>
#include <WString.h>

// Shared BLE identity helpers: advertisement name, FastPair model, vendor and
// appearance. Used by BLE Scan, BLE Suite, Ninebot and the sniffer so every
// screen labels a device the same way instead of falling back to a bare MAC.

struct BleFastPairModel {
    uint32_t id;
    const char *name;
    const char *type;
};

const BleFastPairModel *bleFastPairLookup(uint32_t modelId);
String bleFastPairName(uint32_t modelId);
String bleFastPairType(uint32_t modelId);

// 3-byte FastPair model id from service data 0xFE2C, or 0 when absent.
uint32_t bleFastPairModelFromAdvertisement(const NimBLEAdvertisedDevice *device);

String bleVendorFromCompanyId(uint16_t companyId);
String bleVendorFromOui(const NimBLEAddress &address);
String bleAppearanceLabel(uint16_t appearance);

// Sanitizes a raw advertisement/GATT name: printable ASCII, collapsed spaces,
// bounded length. Returns "" when nothing usable is left.
String bleSanitizeName(const String &raw, size_t maxLen = 26);

// Best label available without connecting: advertised name -> FastPair model
// -> manufacturer/appearance/OUI. May return "" when the device reveals
// nothing; callers should then show the MAC.
// Display label for a device that advertises no name. `allowGenericLabel`
// controls the final fallback ("Random device"): pass false from a caller that
// is about to try GATT, so a generic label never masks a real name.
String bleAdvertisementLabel(const NimBLEAdvertisedDevice *device, bool allowGenericLabel = true);

// Short-lived GATT connection that reads Device Name (0x2A00), Model Number
// (0x2A24) and Manufacturer Name (0x2A29). Fills the non-empty outputs and
// returns true when at least one was readable. Never leaves a client behind.
bool bleResolveGattIdentity(
    const NimBLEAddress &address, String &name, String &model, String &vendor, uint16_t timeoutMs = 1400
);

#endif // BLE_NAMES_H
