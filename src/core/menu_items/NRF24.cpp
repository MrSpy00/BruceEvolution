#include "NRF24.h"
#include "core/display.h"
#include "core/utils.h"
#include "modules/NRF24/nrf_common.h"
#include "modules/NRF24/nrf_jammer.h"
#include "modules/NRF24/nrf_mousejack.h"
#include "modules/NRF24/nrf_spectrum.h"

void NRF24Menu::optionsMenu() {
#ifdef BRUCE_EVOLUTION
    // Ask once, the first time this menu is opened on a device that has not
    // answered yet. Picking wrong is what makes a capacitor-less PA+LNA module
    // reset the board mid-TX, so the question comes before any feature runs.
    if (bruceConfig.nrf24PowerProfile < 0 || bruceConfig.nrf24PowerProfile > 1) {
        nrf24PowerProfileMenu();
    }
#endif

    while (true) {
        returnToMenu = false;
        std::vector<Option> localOptions;
        localOptions.push_back({"Information", nrf_info});
        localOptions.push_back({"Spectrum", nrf_spectrum});
#if !defined(LITE_VERSION)
        localOptions.push_back({"MouseJack", nrf_mousejack});
#endif
        localOptions.push_back({"NRF Jammer", nrf_jammer});

#ifdef BRUCE_EVOLUTION
        // Power profile: the single most common failure is a PA+LNA module with
        // no decoupling capacitor, which browns the board out mid-TX. Exposing
        // the choice here lets anyone without a capacitor still run every NRF24
        // feature instead of watching the device reboot.
        localOptions.push_back(
            {"Power: " + String(nrf24LowSagMode() ? "No capacitor" : "Capacitor ok"),
             []() { nrf24PowerProfileMenu(); }}
        );
#endif

        if (!bruceConfigPins.NRF24_presets.empty())
            localOptions.push_back({"Config pins", [this]() { configMenu(); }});

        localOptions.push_back({"Main Menu", backToMenu});

        int selected = loopOptions(localOptions, MENU_TYPE_SUBMENU, "NRF24");
        if (selected == -1 || selected == (int)localOptions.size() - 1 || returnToMenu) {
            returnToMenu = false;
            return;
        }
    }
}

#ifdef BRUCE_EVOLUTION
// Asks once whether the module has a decoupling capacitor and stores the answer.
// Shown the first time the NRF24 menu is opened on a device whose config predates
// the setting, so nobody has to find the option before their first scan.
void nrf24PowerProfileMenu() {
    // Back stores the full-power default. Otherwise the prompt would reappear
    // every time the menu opens on an unanswered config, and the "Power:" row
    // stays available for changing it later.
    std::vector<Option> opts = {
        {"Has capacitor", []() { bruceConfig.setNrf24PowerProfile(0); }},
        {"No capacitor", []() { bruceConfig.setNrf24PowerProfile(1); }},
        {"Back", []() { bruceConfig.setNrf24PowerProfile(0); }},
    };

    loopOptions(opts, MENU_TYPE_SUBMENU, "Module power");

    // Explain the trade the moment it changes, so "why is my range shorter?"
    // answers itself.
    if (nrf24LowSagMode()) {
        displayWarning("Low power: stable without a capacitor, shorter range", true);
    }
}
#endif

void NRF24Menu::configMenu() {
    while (true) {
        int idx = 0;
        for (size_t i = 0; i < bruceConfigPins.NRF24_presets.size(); i++) {
            const BruceConfigPins::SPIPins &p = bruceConfigPins.NRF24_presets[i].pins;
            if (bruceConfigPins.NRF24_bus.sck == p.sck && bruceConfigPins.NRF24_bus.mosi == p.mosi &&
                bruceConfigPins.NRF24_bus.cs == p.cs) {
                idx = (int)i;
                break;
            }
        }

        std::vector<Option> localOptions;
        for (size_t i = 0; i < bruceConfigPins.NRF24_presets.size(); i++) {
            localOptions.push_back(
                {bruceConfigPins.NRF24_presets[i].label,
                 [i]() { bruceConfigPins.setNrf24Pins(bruceConfigPins.NRF24_presets[i].pins); }}
            );
        }
        localOptions.push_back({"Back", []() {}});

        int selected = loopOptions(localOptions, MENU_TYPE_SUBMENU, "RF Config", idx);
        if (selected == -1 || selected == (int)localOptions.size() - 1 || returnToMenu) { return; }
    }
}

void NRF24Menu::drawIcon(float scale) {
    clearIconArea();
    int iconW = scale * 80;
    int iconH = scale * 60;

    if (iconW % 2 != 0) iconW++;
    if (iconH % 2 != 0) iconH++;

    int caseW = 3 * iconW / 4;
    int caseH = 2 * iconH / 3;
    int caseX = iconCenterX - iconW / 2;
    int caseY = iconCenterY - iconH / 6;

    int antW = iconW / 8;
    int connR = iconH / 20;

    // Case
    tft.drawRect(caseX, caseY, caseW, caseH, bruceConfig.priColor);

    // Antenna
    tft.fillRect(caseX + caseW, caseY + caseH / 2 - antW / 2, antW, antW, bruceConfig.priColor);
    tft.fillRoundRect(
        caseX + caseW + antW,
        caseY + caseH - iconH,
        antW,
        iconH - caseH / 2 + antW / 2,
        antW / 2,
        bruceConfig.priColor
    );

    // Connectors
    tft.fillCircle(caseX + caseW / 6, caseY + 1 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 6, caseY + 2 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 6, caseY + 3 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 6, caseY + 4 * caseH / 5, connR, bruceConfig.priColor);

    tft.fillCircle(caseX + caseW / 3, caseY + 1 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 3, caseY + 2 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 3, caseY + 3 * caseH / 5, connR, bruceConfig.priColor);
    tft.fillCircle(caseX + caseW / 3, caseY + 4 * caseH / 5, connR, bruceConfig.priColor);

    // Chip
    tft.fillRect(
        caseX + caseW - 2 * antW - connR, caseY + caseH / 2 - antW / 2, antW, antW, bruceConfig.priColor
    );
}
