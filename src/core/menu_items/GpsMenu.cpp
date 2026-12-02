#include "GpsMenu.h"
#include "core/display.h"
#include "core/settings.h"
#include "core/utils.h"
#include "modules/gps/gps_tracker.h"
#include "modules/gps/wardriving.h"
#include <math.h>

void GpsMenu::optionsMenu() {
    while (true) {
        returnToMenu = false;
        std::vector<Option> localOptions = {
            {"Wardriving",  [this]() { wardrivingMenu(); }},
#if !defined(LITE_VERSION)
            {"GPS Tracker", [=]() { GPSTracker(); }       },
#endif
            {"Config",      [this]() { configMenu(); }    },
            {"Main Menu",   backToMenu                    },
        };

        String txt = "GPS (" + String(bruceConfigPins.gpsBaudrate) + " bps)";
        int selected = loopOptions(localOptions, MENU_TYPE_SUBMENU, txt.c_str());
        if (selected == -1 || selected == (int)localOptions.size() - 1 || returnToMenu) {
            returnToMenu = false;
            return;
        }
    }
}

void GpsMenu::wardrivingMenu() {
    while (true) {
        std::vector<Option> localOptions = {
            {"Scan WiFi Networks", []() { Wardriving(true, false); }},
            {"Scan BLE Devices",   []() { Wardriving(false, true); }},
            {"Scan Both",          []() { Wardriving(true, true); } },
            {"Back",               []() {}                          },
        };

        int selected = loopOptions(localOptions, MENU_TYPE_SUBMENU, "Wardriving");
        if (selected == -1 || selected == (int)localOptions.size() - 1 || returnToMenu) { return; }
    }
}
void GpsMenu::configMenu() {
    while (true) {
        std::vector<Option> localOptions = {
            {"Baudrate", setGpsBaudrateMenu                                 },
            {"GPS Pins", [=]() { setUARTPinsMenu(bruceConfigPins.gps_bus); }},
            {"Back",     []() {}                                            },
        };

        int selected = loopOptions(localOptions, MENU_TYPE_SUBMENU, "GPS Config");
        if (selected == -1 || selected == (int)localOptions.size() - 1 || returnToMenu) { return; }
    }
}

void GpsMenu::drawIcon(float scale) {
    clearIconArea();
    int radius = scale * 18;
    if (radius % 2 != 0) radius++;

    int tangentX = sqrt(radius * radius - (radius / 2 * radius / 2));
    int32_t tangentY = radius / 2;

    tft.fillCircle(iconCenterX, iconCenterY - radius / 2, radius, bruceConfig.priColor);
    tft.fillTriangle(
        iconCenterX - tangentX,
        iconCenterY - radius / 2 + tangentY,
        iconCenterX + tangentX,
        iconCenterY - radius / 2 + tangentY,
        iconCenterX,
        iconCenterY + 1.5 * radius,
        bruceConfig.priColor
    );
    tft.fillCircle(iconCenterX, iconCenterY - radius / 2, radius / 2, bruceConfig.bgColor);

    tft.drawEllipse(iconCenterX, iconCenterY + 1.5 * radius, 1.5 * radius, radius / 2, bruceConfig.priColor);
}
