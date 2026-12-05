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

// Sanitizes a raw advertisement/GATT name: printable ASCII (with UTF-8 Latin/Turkish
// transliteration), collapsed spaces, bounded length. Returns "" when unusable.
String bleSanitizeName(const String &raw, size_t maxLen = 26);

// Compact last-2-octet suffix ("A1B2" -> "AA:BB") for disambiguating same-model devices.
String bleShortMacTail(const String &mac);

// Session cache helpers so resolved GATT/identity labels persist across scans in RAM.
String bleCacheLookupName(const NimBLEAddress &address);
void bleCacheRemember(const NimBLEAddress &address, const String &label);

// Best label available without connecting: session cache -> advertised name ->
// FastPair model -> Apple/Samsung/Microsoft/ServiceData -> vendor/appearance/OUI.
// Pass allowGenericLabel=false before attempting GATT so generic labels don't mask GATT.
String bleAdvertisementLabel(const NimBLEAdvertisedDevice *device, bool allowGenericLabel = true);

// True when `label` is only a class descriptor ("Windows Device", "Apple
// Device", "Audio") rather than a real product identity. Callers use this to
// decide whether a GATT connect is still worth trying, instead of treating any
// non-empty string as a resolved name.
bool bleLabelIsGeneric(const String &label);

// Short-lived GATT connection that reads Device Name (0x2A00), Model Number
// (0x2A24) and Manufacturer Name (0x2A29). Checks & updates session cache.
bool bleResolveGattIdentity(
    const NimBLEAddress &address, String &name, String &model, String &vendor, uint16_t timeoutMs = 1400
);

#endif // BLE_NAMES_H
