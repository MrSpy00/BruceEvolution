#include "ble_names.h"

#include <Arduino.h>
#include <algorithm>
#include <cstring>

// FastPair model ids used by the suite's popup spam and identification screens.
// Kept in one place so BLE Scan, BLE Suite and the sniffer agree.
const BleFastPairModel ble_fastpair_models[] = {
    {0x000047, "Pixel Buds Pro",         "Headphones"},
    {0x000048, "Pixel Buds A-Series",    "Headphones"},
    {0x0000E5, "Google Pixel Buds",      "Headphones"},
    {0x0000C5, "Pixel Watch 2",          "Watch"     },
    {0x0000C6, "Pixel Watch 3",          "Watch"     },
    {0x00000A, "Galaxy Buds Live",       "Headphones"},
    {0x0000F0, "Galaxy Buds2",           "Headphones"},
    {0x0000B0, "Galaxy Buds2 Pro",       "Headphones"},
    {0x0000A0, "Galaxy Buds FE",         "Headphones"},
    {0x0000E1, "Galaxy Buds Live",       "Headphones"},
    {0x0000E2, "Galaxy Buds Pro",        "Headphones"},
    {0x0000C0, "Galaxy Buds3",           "Headphones"},
    {0x0000C1, "Galaxy Watch 4",         "Watch"     },
    {0x0000E3, "Galaxy Watch 4 Classic", "Watch"     },
    {0x0000C2, "Galaxy Watch 5",         "Watch"     },
    {0x0000E4, "Galaxy Watch 5 Pro",     "Watch"     },
    {0x0000C3, "Galaxy Watch 6",         "Watch"     },
    {0x0000C4, "Galaxy Watch Ultra",     "Watch"     },
    {0x0000D1, "Galaxy Home",            "Speaker"   },
    {0x0000D0, "Sony WF-1000XM5",        "Headphones"},
    {0x0000E0, "Sony WH-1000XM5",        "Headphones"},
    {0x0000E6, "Sony LinkBuds S",        "Headphones"},
    {0x0000D2, "Sony SRS-XB100",         "Speaker"   },
    {0x0000F5, "Bose QC Ultra",          "Headphones"},
    {0x0000F6, "Bose QC Earbuds II",     "Headphones"},
    {0x0000D4, "Bose SoundLink Flex",    "Speaker"   },
    {0x0000EA, "Bose SoundLink Micro",   "Speaker"   },
    {0x0000F7, "JBL Tune 230NC",         "Headphones"},
    {0x0000D3, "JBL Flip 6",             "Speaker"   },
    {0x0000E9, "JBL Go 3",               "Speaker"   },
    {0x0000F8, "Nothing Ear (2)",        "Headphones"},
    {0x0000E7, "Nothing Ear (1)",        "Headphones"},
    {0x0000E8, "Nothing Ear (stick)",    "Headphones"},
    {0x0000D5, "Marshall Emberton",      "Speaker"   },
    {0x0000D6, "Google Nest Audio",      "Speaker"   },
    {0x000006, "AirPods Pro",            "Headphones"},
    {0xF00100, "Fun Device 1",           "Fun"       },
    {0xF00101, "Fun Device 2",           "Fun"       },
    {0xF00103, "Fun Device 3",           "Fun"       },
    {0xF00104, "Fun Device 4",           "Fun"       },
    {0xF00105, "Fun Device 5",           "Fun"       },
    {0xF01011, "Prank Device 1",         "Prank"     },
    {0xF38C02, "Prank Device 2",         "Prank"     },
    {0xF00106, "Prank Device 3",         "Prank"     },
    {0,        nullptr,                  nullptr     }
};

const BleFastPairModel *bleFastPairLookup(uint32_t modelId) {
    for (int i = 0; ble_fastpair_models[i].name != nullptr; i++) {
        if (ble_fastpair_models[i].id == modelId) return &ble_fastpair_models[i];
    }
    return nullptr;
}

String bleFastPairName(uint32_t modelId) {
    const BleFastPairModel *m = bleFastPairLookup(modelId);
    return m ? String(m->name) : String("");
}

String bleFastPairType(uint32_t modelId) {
    const BleFastPairModel *m = bleFastPairLookup(modelId);
    return m ? String(m->type) : String("");
}

uint32_t bleFastPairModelFromAdvertisement(const NimBLEAdvertisedDevice *device) {
    if (!device) return 0;

    // FastPair service data: UUID 0xFE2C, then a 3-byte big-endian model id.
    std::string sd = device->getServiceData(NimBLEUUID((uint16_t)0xFE2C));
    if (sd.size() >= 3) {
        return ((uint32_t)(uint8_t)sd[0] << 16) | ((uint32_t)(uint8_t)sd[1] << 8) | (uint8_t)sd[2];
    }

    // Some stacks expose the same payload as manufacturer data with company id
    // 0xFE2C. The model follows the two company-id bytes.
    std::string md = device->getManufacturerData();
    if (md.size() >= 5 && (uint8_t)md[0] == 0x2C && (uint8_t)md[1] == 0xFE) {
        return ((uint32_t)(uint8_t)md[2] << 16) | ((uint32_t)(uint8_t)md[3] << 8) | (uint8_t)md[4];
    }
    return 0;
}

struct BleCompanyName {
    uint16_t id;
    const char *name;
};

static const BleCompanyName ble_companies[] = {
    {0x0001, "Ericsson"   },
    {0x0002, "Intel"      },
    {0x0006, "Microsoft"  },
    {0x0008, "Motorola"   },
    {0x000A, "CSR"        },
    {0x000D, "TI"         },
    {0x000E, "Toshiba"    },
    {0x000F, "Broadcom"   },
    {0x001D, "Qualcomm"   },
    {0x0022, "Dialog"     },
    {0x0030, "ST"         },
    {0x004C, "Apple"      },
    {0x0059, "Nordic"     },
    {0x0065, "HP"         },
    {0x0075, "Samsung"    },
    {0x0078, "Nike"       },
    {0x0087, "Garmin"     },
    {0x009E, "Bose"       },
    {0x00D2, "Dialog"     },
    {0x00E0, "Google"     },
    {0x010F, "Huawei"     },
    {0x0118, "Radius"     },
    {0x012D, "Sony"       },
    {0x0131, "Infineon"   },
    {0x013A, "Logitech"   },
    {0x0157, "Anker"      },
    {0x015D, "Fitbit"     },
    {0x0171, "Amazon"     },
    {0x018E, "Google"     },
    {0x01DA, "Fitbit"     },
    {0x022B, "Tesla"      },
    {0x027D, "Huawei"     },
    {0x02D5, "Sonos"      },
    {0x02E5, "Espressif"  },
    {0x0310, "Amazfit"    },
    {0x038F, "Xiaomi"     },
    {0x0499, "Ruuvi"      },
    {0x0583, "Soundcore"  },
    {0x060F, "Signify"    },
    {0x067C, "Tile"       },
    {0x072F, "OnePlus"    },
    {0x079A, "Oppo"       },
    {0x08A9, "Realme"     },
    {0x0941, "Nothing"    },
    {0x0A12, "QCY"        },
    {0,      nullptr      }
};

String bleVendorFromCompanyId(uint16_t companyId) {
    for (int i = 0; ble_companies[i].name != nullptr; i++) {
        if (ble_companies[i].id == companyId) return String(ble_companies[i].name);
    }
    return "";
}

struct BleOuiName {
    const char *prefix;
    const char *name;
};

// Only public/static addresses reach this table; randomised addresses have no
// meaningful OUI and fall through to the appearance/company label instead.
static const BleOuiName ble_ouis[] = {
    {"00:1A:2B", "Apple"    },
    {"00:1E:52", "Apple"    },
    {"00:25:00", "Apple"    },
    {"3C:15:C2", "Apple"    },
    {"68:AB:1E", "Apple"    },
    {"8C:85:90", "Apple"    },
    {"9C:04:EB", "Apple"    },
    {"A4:83:E7", "Apple"    },
    {"D0:81:7A", "Apple"    },
    {"F0:18:98", "Apple"    },
    {"00:1E:DF", "Samsung"  },
    {"00:23:E7", "Samsung"  },
    {"00:24:FE", "Samsung"  },
    {"00:26:5C", "Samsung"  },
    {"08:37:3D", "Samsung"  },
    {"34:23:BA", "Samsung"  },
    {"5C:0A:5B", "Samsung"  },
    {"78:1F:DB", "Samsung"  },
    {"8C:77:12", "Samsung"  },
    {"C8:BA:94", "Samsung"  },
    {"E8:50:8B", "Samsung"  },
    {"28:6C:07", "Xiaomi"   },
    {"34:CE:00", "Xiaomi"   },
    {"64:B4:73", "Xiaomi"   },
    {"78:11:DC", "Xiaomi"   },
    {"8C:BE:BE", "Xiaomi"   },
    {"98:FA:E3", "Xiaomi"   },
    {"F0:B4:29", "Xiaomi"   },
    {"04:BD:70", "Huawei"   },
    {"24:69:68", "Huawei"   },
    {"48:00:31", "Huawei"   },
    {"5C:7D:5E", "Huawei"   },
    {"78:1D:FA", "Huawei"   },
    {"8C:34:FD", "Huawei"   },
    {"B0:5B:67", "Huawei"   },
    {"04:5D:4B", "Sony"     },
    {"30:F9:ED", "Sony"     },
    {"54:42:49", "Sony"     },
    {"78:84:3C", "Sony"     },
    {"FC:0F:E6", "Sony"     },
    {"00:0D:88", "Microsoft"},
    {"00:12:5A", "Microsoft"},
    {"28:18:78", "Microsoft"},
    {"7C:1E:52", "Microsoft"},
    {"00:1A:11", "Google"   },
    {"3C:5A:B4", "Google"   },
    {"54:60:09", "Google"   },
    {"94:EB:2C", "Google"   },
    {"F4:F5:D8", "Google"   },
    {"00:09:BF", "Nintendo" },
    {"00:1B:FC", "Nintendo" },
    {"98:B6:E9", "Nintendo" },
    {nullptr,    nullptr    }
};

String bleVendorFromOui(const NimBLEAddress &address) {
    String mac = String(address.toString().c_str());
    mac.toUpperCase();
    for (int i = 0; ble_ouis[i].prefix != nullptr; i++) {
        if (mac.startsWith(ble_ouis[i].prefix)) return String(ble_ouis[i].name);
    }
    return "";
}

String bleAppearanceLabel(uint16_t appearance) {
    switch (appearance) {
        case 0x0040: return "Phone";
        case 0x0080: return "Computer";
        case 0x00C0: return "Watch";
        case 0x0100: return "Clock";
        case 0x0140: return "Display";
        case 0x0180: return "Remote";
        case 0x01C0: return "Glasses";
        case 0x0200: return "Tag";
        case 0x0240: return "Keyring";
        case 0x0280: return "Media Player";
        case 0x02C0: return "Scanner";
        case 0x0340: return "Heart Sensor";
        case 0x03C1: return "Keyboard";
        case 0x03C2: return "Mouse";
        case 0x03C3: return "Joystick";
        case 0x03C4: return "Gamepad";
        case 0x03C5: return "Tablet";
        case 0x03C6: return "Card Reader";
        case 0x03C7: return "Pen";
        case 0x03C8: return "Barcode Scanner";
        case 0x03C9: return "Touchpad";
        case 0x0440: return "Fitness Sensor";
        case 0x0480: return "Cycling Sensor";
        case 0x04C0: return "Oximeter";
        case 0x0500: return "Scale";
        case 0x0540: return "Scooter";
        case 0x06C0: return "Fitness Tracker";
        case 0x0940: return "Headset";
        case 0x0941: return "Headphones";
        case 0x0942: return "Speaker";
        case 0x0943: return "Speaker";
        case 0x0944: return "Earbuds";
        case 0x0945: return "Hearing Aid";
        default: return "";
    }
}

String bleSanitizeName(const String &raw, size_t maxLen) {
    String out;
    out.reserve(raw.length() < maxLen ? raw.length() : maxLen);
    bool lastSpace = false;
    for (size_t i = 0; i < raw.length() && out.length() < maxLen; i++) {
        uint8_t c = (uint8_t)raw.charAt(i);
        // Transliterate common 2-byte UTF-8 Latin/Turkish characters and 3-byte smart punctuation
        if ((c == 0xC3 || c == 0xC4 || c == 0xC5) && (i + 1) < raw.length()) {
            uint8_t c2 = (uint8_t)raw.charAt(i + 1);
            char mapped = 0;
            if (c == 0xC3) {
                if (c2 == 0x87) mapped = 'C';
                else if (c2 == 0xA7) mapped = 'c';
                else if (c2 == 0x96) mapped = 'O';
                else if (c2 == 0xB6) mapped = 'o';
                else if (c2 == 0x9C) mapped = 'U';
                else if (c2 == 0xBC) mapped = 'u';
            } else if (c == 0xC4) {
                if (c2 == 0x9E) mapped = 'G';
                else if (c2 == 0x9F) mapped = 'g';
                else if (c2 == 0xB0) mapped = 'I';
                else if (c2 == 0xB1) mapped = 'i';
            } else if (c == 0xC5) {
                if (c2 == 0x9E) mapped = 'S';
                else if (c2 == 0x9F) mapped = 's';
            }
            i++;
            if (mapped) {
                out += mapped;
                lastSpace = false;
            }
            continue;
        }
        if (c == 0xE2 && (i + 2) < raw.length()) {
            uint8_t b1 = (uint8_t)raw.charAt(i + 1);
            uint8_t b2 = (uint8_t)raw.charAt(i + 2);
            if (b1 == 0x80 && (b2 == 0x98 || b2 == 0x99)) {
                out += '\'';
                lastSpace = false;
            } else if (b1 == 0x80 && (b2 == 0x93 || b2 == 0x94)) {
                out += '-';
                lastSpace = false;
            }
            i += 2;
            continue;
        }
        if (c >= 0x20 && c <= 0x7E) {
            if (c == ' ') {
                if (out.length() == 0 || lastSpace) continue;
                lastSpace = true;
            } else {
                lastSpace = false;
            }
            out += (char)c;
        }
    }
    out.trim();
    return out;
}

String bleShortMacTail(const String &mac) {
    if (mac.length() < 5) return mac;
    String tail = mac.substring(mac.length() - 5);
    tail.toUpperCase();
    return tail;
}

namespace {
struct BleIdentityCacheEntry {
    char mac[18];
    char name[32];
};
constexpr size_t BLE_CACHE_CAP = 32;

// Devices that just refused a GATT connect (beacons, unpaired trackers, phones
// with a closed GATT server). Remembering them keeps a scan from spending its
// whole budget retrying the same silent advertiser on every pass.
constexpr size_t BLE_FAIL_CAP = 32;
constexpr unsigned long BLE_FAIL_TTL_MS = 120000;
struct BleFailEntry {
    char mac[18];
    unsigned long at;
};
BleIdentityCacheEntry s_bleCache[BLE_CACHE_CAP] = {};
size_t s_bleCacheCount = 0;
size_t s_bleCacheWriteIdx = 0;
BleFailEntry s_bleFail[BLE_FAIL_CAP] = {};
size_t s_bleFailCount = 0;
size_t s_bleFailWriteIdx = 0;
} // namespace

static bool bleRecentlyFailed(const String &mac) {
    unsigned long now = millis();
    for (size_t i = 0; i < s_bleFailCount; ++i) {
        if (mac.equals(s_bleFail[i].mac)) {
            // Expired entries simply stop matching; no need to erase them.
            return (now - s_bleFail[i].at) < BLE_FAIL_TTL_MS;
        }
    }
    return false;
}

static void bleMarkFailed(const String &mac) {
    for (size_t i = 0; i < s_bleFailCount; ++i) {
        if (mac.equals(s_bleFail[i].mac)) {
            s_bleFail[i].at = millis();
            return;
        }
    }
    size_t idx = (s_bleFailCount < BLE_FAIL_CAP) ? s_bleFailCount++ : s_bleFailWriteIdx;
    s_bleFailWriteIdx = (idx + 1) % BLE_FAIL_CAP;
    strncpy(s_bleFail[idx].mac, mac.c_str(), sizeof(s_bleFail[idx].mac) - 1);
    s_bleFail[idx].mac[sizeof(s_bleFail[idx].mac) - 1] = '\0';
    s_bleFail[idx].at = millis();
}

String bleCacheLookupName(const NimBLEAddress &address) {
    if (address.isNull()) return "";
    String mac = String(address.toString().c_str());
    mac.toUpperCase();
    for (size_t i = 0; i < s_bleCacheCount; ++i) {
        if (mac.equals(s_bleCache[i].mac)) return String(s_bleCache[i].name);
    }
    return "";
}

void bleCacheRemember(const NimBLEAddress &address, const String &label) {
    if (address.isNull()) return;
    String clean = bleSanitizeName(label, 30);
    if (!clean.length()) return;
    String mac = String(address.toString().c_str());
    mac.toUpperCase();

    for (size_t i = 0; i < s_bleCacheCount; ++i) {
        if (mac.equals(s_bleCache[i].mac)) {
            strncpy(s_bleCache[i].name, clean.c_str(), sizeof(s_bleCache[i].name) - 1);
            s_bleCache[i].name[sizeof(s_bleCache[i].name) - 1] = '\0';
            return;
        }
    }
    size_t idx = (s_bleCacheCount < BLE_CACHE_CAP) ? s_bleCacheCount++ : s_bleCacheWriteIdx;
    s_bleCacheWriteIdx = (idx + 1) % BLE_CACHE_CAP;
    strncpy(s_bleCache[idx].mac, mac.c_str(), sizeof(s_bleCache[idx].mac) - 1);
    s_bleCache[idx].mac[sizeof(s_bleCache[idx].mac) - 1] = '\0';
    strncpy(s_bleCache[idx].name, clean.c_str(), sizeof(s_bleCache[idx].name) - 1);
    s_bleCache[idx].name[sizeof(s_bleCache[idx].name) - 1] = '\0';
}

static String bleAppleAudioModelLabel(uint16_t model) {
    switch (model) {
        case 0x0220: return "AirPods";
        case 0x0F20: return "AirPods 2";
        case 0x1320: return "AirPods 3";
        case 0x1920: return "AirPods 4";
        case 0x1B20: return "AirPods 4 ANC";
        case 0x0E20: return "AirPods Pro";
        case 0x1420:
        case 0x2420: return "AirPods Pro 2";
        case 0x0A20:
        case 0x1F20: return "AirPods Max";
        case 0x0320: return "Powerbeats3";
        case 0x0B20: return "Powerbeats Pro";
        case 0x0C20: return "Beats Solo Pro";
        case 0x1020: return "Beats Flex";
        case 0x1120: return "Beats Studio Buds";
        case 0x1220: return "Beats Fit Pro";
        case 0x1620: return "Beats Buds+";
        case 0x1720: return "Beats Studio Pro";
        default: return "Apple Audio";
    }
}

static String bleManufacturerSpecificLabel(uint16_t companyId, const std::string &manuf) {
    if (companyId == 0x004C && manuf.size() >= 4) {
        uint8_t msgType = (uint8_t)manuf[2];
        switch (msgType) {
            case 0x02: return "Apple iBeacon";
            case 0x05: return "Apple AirDrop";
            case 0x07:
                if (manuf.size() >= 6) {
                    uint16_t model = (uint16_t)(uint8_t)manuf[4] | ((uint16_t)(uint8_t)manuf[5] << 8);
                    return bleAppleAudioModelLabel(model);
                }
                return "Apple Audio";
            case 0x09: return "Apple AirPlay";
            case 0x0C: return "Apple Handoff";
            case 0x0F: return "Apple Nearby";
            case 0x10: return "Apple Device";
            case 0x12:
            case 0x14: return "Apple FindMy";
            default: return "Apple Device";
        }
    }
    if (companyId == 0x0075 && manuf.size() >= 4) {
        uint8_t sub = (uint8_t)manuf[2];
        if (sub == 0x02) return "Samsung SmartTag";
        if (sub == 0x42) return "Samsung Galaxy";
        return "Samsung Device";
    }
    if (companyId == 0x0006 && manuf.size() >= 3) {
        uint8_t sub = (uint8_t)manuf[2];
        if (sub == 0x03) return "MS Swift Pair";
        if (sub == 0x01) return "Windows Device";
    }
    return "";
}

String bleAdvertisementLabel(const NimBLEAdvertisedDevice *device, bool allowGenericLabel) {
    if (!device) return "";

    // A real advertisement name wins and is worth caching: it is the vendor's
    // own string, not a guess.
    String name = bleSanitizeName(String(device->getName().c_str()));
    if (name.length()) {
        bleCacheRemember(device->getAddress(), name);
        return name;
    }

    // Reuse previously resolved GATT / FastPair identity for this address when
    // advertising rotates to a nameless packet in subsequent scans.
    String cached = bleCacheLookupName(device->getAddress());
    if (cached.length()) return cached;

    uint32_t modelId = bleFastPairModelFromAdvertisement(device);
    if (modelId) {
        String fpName = bleFastPairName(modelId);
        if (fpName.length()) {
            bleCacheRemember(device->getAddress(), fpName);
            return fpName;
        }
        return "FastPair device";
    }

    // Check advertised Service Data UUIDs (MiBeacon, Tile, FindMy/SmartTag, Exposure, etc.)
    const uint8_t sdCount = device->getServiceDataCount();
    for (uint8_t i = 0; i < sdCount; i++) {
        std::string u = device->getServiceDataUUID(i).toString();
        if (u.find("fe95") != std::string::npos) return "Xiaomi MiBeacon";
        if (u.find("fd5a") != std::string::npos || u.find("fd59") != std::string::npos)
            return "Samsung SmartTag";
        if (u.find("feed") != std::string::npos) return "Tile Tracker";
        if (u.find("fd6f") != std::string::npos) return "Exposure Beacon";
        if (u.find("feaa") != std::string::npos) return "Eddystone Beacon";
        if (u.find("fcf1") != std::string::npos || u.find("fe9f") != std::string::npos)
            return "Google Device";
    }

    // Caller explicitly asked for a bare-MAC fallback (usually a display path
    // that will not connect): return the cheap descriptors below.
    // Otherwise the caller is deciding whether a GATT read is still worthwhile,
    // so return "" — a class descriptor must not be mistaken for a real name.
    String vendor;
    std::string manuf = device->getManufacturerData();
    if (manuf.size() >= 2) {
        uint16_t cid = (uint16_t)(uint8_t)manuf[0] | ((uint16_t)(uint8_t)manuf[1] << 8);
        String specific = bleManufacturerSpecificLabel(cid, manuf);
        if (specific.length() && !allowGenericLabel) return ""; // not a product name
        if (specific.length()) return specific;
        vendor = bleVendorFromCompanyId(cid);
    }

    if (!vendor.length() && device->getAddressType() == BLE_ADDR_PUBLIC) {
        vendor = bleVendorFromOui(device->getAddress());
    }

    // Appearance from well-known service UUIDs when the device advertises no
    // appearance value (very common on audio gear).
    String svcType;
    {
        const uint8_t count = device->getServiceUUIDCount();
        for (uint8_t i = 0; i < count && !svcType.length(); i++) {
            std::string u = device->getServiceUUID(i).toString();
            if (u.find("110a") != std::string::npos || u.find("110b") != std::string::npos ||
                u.find("110e") != std::string::npos || u.find("1108") != std::string::npos)
                svcType = "Audio";
            else if (u.find("111e") != std::string::npos || u.find("111f") != std::string::npos)
                svcType = "Headset";
            else if (u.find("1812") != std::string::npos)
                svcType = "HID";
            else if (u.find("180f") != std::string::npos)
                svcType = "Sensor";
        }
    }

    String type = bleAppearanceLabel(device->getAppearance());
    if (!type.length()) type = svcType;

    // A conclusion-only label ("Audio", "Windows Device") is still a class, not
    // an identity. Suppress it when the caller is about to try GATT.
    if (!allowGenericLabel) return "";

    if (vendor.length() && type.length()) return vendor + " " + type;
    if (vendor.length()) return vendor + " device";
    if (type.length()) return type;

    if (device->getAddressType() != BLE_ADDR_PUBLIC) return "Random device";
    return "";
}

bool bleLabelIsGeneric(const String &label) {
    if (!label.length()) return true;

    // Class descriptors the fallback chain invents. None of them is a product
    // name, so a GATT read can still do better than what is on screen.
    static const char *const generic[] = {
        "Random device",   "Audio",      "Headset",     "HID",         "Sensor",
        "Phone",           "Computer",   "Watch",       "Clock",       "Display",
        "Remote",          "Glasses",    "Tag",         "Keyring",     "Media Player",
        "Scanner",         "Heart Sensor", "Keyboard",  "Mouse",       "Joystick",
        "Gamepad",         "Tablet",     "Card Reader", "Pen",         "Barcode Scanner",
        "Touchpad",        "Fitness Sensor", "Cycling Sensor", "Oximeter", "Scale",
        "Scooter",         "Fitness Tracker", "Earbuds", "Hearing Aid", nullptr
    };
    for (int i = 0; generic[i] != nullptr; i++) {
        if (label.equalsIgnoreCase(generic[i])) return true;
    }

    // "<Vendor> device" / "<Vendor> <Type>" are still only a make, not a model.
    if (label.endsWith(" device")) return true;
    return false;
}

static String bleReadGattChar(NimBLEClient *client, const NimBLEUUID &serviceUuid, const NimBLEUUID &charUuid) {
    if (!client || !client->isConnected()) return "";
    NimBLERemoteService *service = client->getService(serviceUuid);
    if (!service) return "";
    NimBLERemoteCharacteristic *ch = service->getCharacteristic(charUuid);
    if (!ch || !ch->canRead()) return "";
    try {
        NimBLEAttValue value = ch->readValue();
        if (value.length() == 0) return "";
        String raw((const char *)value.data(), value.length());
        return bleSanitizeName(raw);
    } catch (...) { return ""; }
}

// Reads a string characteristic by its 16-bit value UUID from wherever the
// device put it. Generic Access usually has 0x2A00, but plenty of devices only
// expose Model/Manufacturer in Device Information, and a few use a vendor
// service with the same characteristic UUID.
static String bleReadGattString(NimBLEClient *client, uint16_t serviceUuid, uint16_t charUuid) {
    return bleReadGattChar(client, NimBLEUUID(serviceUuid), NimBLEUUID(charUuid));
}

// Standard GATT services can appear more than once or be absent while the
// characteristic is still reachable; walk the service list once and read the
// identity characteristics wherever they live.
static bool bleReadIdentityFromAnyService(NimBLEClient *client, String &name, String &model, String &vendor) {
    const NimBLEUUID nameChar((uint16_t)0x2A00);
    const NimBLEUUID modelChar((uint16_t)0x2A24);
    const NimBLEUUID vendorChar((uint16_t)0x2A29);

    const auto &services = client->getServices(true);
    for (const auto *svc : services) {
        if (!svc) continue;
        if (!name.length()) name = bleReadGattChar(client, svc->getUUID(), nameChar);
        if (!model.length()) model = bleReadGattChar(client, svc->getUUID(), modelChar);
        if (!vendor.length()) vendor = bleReadGattChar(client, svc->getUUID(), vendorChar);
        if (name.length() && model.length() && vendor.length()) break;
    }
    return name.length() || model.length() || vendor.length();
}

bool bleResolveGattIdentity(
    const NimBLEAddress &address, String &name, String &model, String &vendor, uint16_t timeoutMs
) {
    name = "";
    model = "";
    vendor = "";
    if (address.isNull() || !NimBLEDevice::isInitialized()) return false;

    // A device that refused a moment ago will refuse again. Skipping it keeps
    // one scan from burning its whole budget on the same silent advertiser.
    String macKey = String(address.toString().c_str());
    macKey.toUpperCase();
    if (bleRecentlyFailed(macKey)) return false;

    NimBLEClient *client = NimBLEDevice::createClient();
    if (!client) return false;

    // Two short attempts beat one long one: headphones often accept the second
    // connect right after dropping the first, and a 1.4 s timeout was shorter
    // than a slow phone's page scan interval. The third attempt matters for
    // devices that only wake their GATT server when the last link dropped.
    client->setConnectTimeout(timeoutMs);
    client->setConnectRetries(0);
    bool connected = client->connect(address, true);
    for (int attempt = 0; !connected && attempt < 3; attempt++) {
        // A failed connect leaves the pending attempt in the host; retrying on
        // the same client object fails with "already connecting". Recreate it.
        NimBLEDevice::deleteClient(client);
        // Back off progressively: the first retry catches a controller still
        // winding down the scan, the last one catches a device whose GATT server
        // only wakes after its previous link timed out.
        delay(120 + attempt * 130);
        client = NimBLEDevice::createClient();
        if (!client) return false;
        client->setConnectTimeout(timeoutMs + attempt * 400);
        client->setConnectRetries(attempt + 1);
        connected = client->connect(address, true);
    }

    if (connected) {
        name = bleReadGattString(client, 0x1800, 0x2A00);
        if (!name.length()) name = bleReadGattString(client, 0x180A, 0x2A00);
        model = bleReadGattString(client, 0x180A, 0x2A24);
        vendor = bleReadGattString(client, 0x180A, 0x2A29);

        // Fall back to a service sweep only when the standard layout gave
        // nothing, so the common case stays fast.
        if (!name.length() && !model.length() && !vendor.length()) {
            bleReadIdentityFromAnyService(client, name, model, vendor);
        }
        // The model string alone is still a useful product name ("MeloBuds Pro").
        if (!name.length() && model.length()) name = model;

        client->disconnect();
        // disconnect() only queues the terminate procedure; deleting the client
        // and stopping the host immediately after trips "ble_hs_stop: failed to
        // terminate connection" on the next deinit.
        delay(120);
    } else {
        bleMarkFailed(macKey);
    }
    NimBLEDevice::deleteClient(client);
    String best = name.length() ? name : (model.length() ? model : (vendor.length() ? vendor + " device" : ""));
    if (best.length()) bleCacheRemember(address, best);
    if (!best.length()) bleMarkFailed(macKey); // reachable but no identity
    return name.length() || model.length() || vendor.length();
}
