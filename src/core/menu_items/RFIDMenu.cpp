#include "RFIDMenu.h"
#include "core/display.h"
#include "core/settings.h"
#include "core/utils.h"
#include "modules/rfid/PN532KillerTools.h"
#include "modules/rfid/amiibo.h"
#include "modules/rfid/chameleon.h"
#include "modules/rfid/pn532ble.h"
#include "modules/rfid/rfid125.h"
#include "modules/rfid/srix_tool.h" //added for srix Tool
#include "modules/rfid/tag_o_matic.h"

#ifndef LITE_VERSION
#include "modules/rfid/emv_reader.hpp"
#endif
void RFIDMenu::optionsMenu() {
    while (true) {
        returnToMenu = false;
        std::vector<Option> localOptions = {
#if !defined(REMOVE_RFID_HW_INTERFACE)  // Remove Hardware interface menu due to lack of external GPIO
            {"Read tag",    [=]() { TagOMatic(); }                     },
#ifndef LITE_VERSION
            {"Read EMV",    [=]() { EMVReader(); }                     },
            {"Read 125kHz", [=]() { RFID125(); }                       },
#endif
            {"Scan tags",   [=]() { TagOMatic(TagOMatic::SCAN_MODE); } },
            {"Load file",   [=]() { TagOMatic(TagOMatic::LOAD_MODE); } },
            {"Erase data",  [=]() { TagOMatic(TagOMatic::ERASE_MODE); }},
#endif
        };

#if !defined(REMOVE_RFID_HW_INTERFACE)
        bool ndefEmulationSupported = bruceConfigPins.rfidModule == PN532_I2C_MODULE ||
                                      bruceConfigPins.rfidModule == PN532_SPI_MODULE ||
                                      bruceConfigPins.rfidModule == PN532_I2C_SPI_MODULE ||
                                      bruceConfigPins.rfidModule == ST25R3916_SPI_MODULE ||
                                      bruceConfigPins.rfidModule == ST25R3916_I2C_MODULE;
        if (ndefEmulationSupported) {
            localOptions.push_back({"Emulate NDEF", [=]() { TagOMatic(TagOMatic::EMULATE_NDEF_MODE); }});
        }
        localOptions.push_back({"Write NDEF", [=]() { TagOMatic(TagOMatic::WRITE_NDEF_MODE); }});
#endif
#ifndef LITE_VERSION
        localOptions.push_back({"Amiibolink", [=]() { Amiibo(); }});
#endif
        localOptions.push_back({"Chameleon", [=]() { Chameleon(); }});
#ifndef LITE_VERSION
        localOptions.push_back({"PN532 BLE", [=]() { Pn532ble(); }});
#if !defined(REMOVE_RFID_HW_INTERFACE)
        localOptions.push_back({"PN532 UART", [=]() { PN532KillerTools(); }});
#endif
#endif
        localOptions.push_back({"Config", [this]() { configMenu(); }});

#if !defined(REMOVE_RFID_HW_INTERFACE)
#ifndef LITE_VERSION
        if (bruceConfigPins.rfidModule == PN532_I2C_MODULE) {
            localOptions.insert(localOptions.begin() + 3, {"SRIX Tool", [=]() { PN532_SRIX(); }});
        }
#endif
#endif

        localOptions.push_back({"Main Menu", backToMenu});

        vTaskDelay(pdMS_TO_TICKS(200));

        String txt = "RFID";
        if (bruceConfigPins.rfidModule == M5_RFID2_MODULE) txt += " (RFID2)";
#ifdef M5STICK
        else if (bruceConfigPins.rfidModule == PN532_I2C_MODULE) txt += " (PN532-G33)";
        else if (bruceConfigPins.rfidModule == PN532_I2C_SPI_MODULE) txt += " (PN532-G36)";
#else
        else if (bruceConfigPins.rfidModule == PN532_I2C_MODULE) txt += " (PN532-I2C)";
#endif
        else if (bruceConfigPins.rfidModule == PN532_SPI_MODULE) txt += " (PN532-SPI)";
        else if (bruceConfigPins.rfidModule == RC522_SPI_MODULE) txt += " (RC522-SPI)";
#if !defined(LITE_VERSION)
        else if (bruceConfigPins.rfidModule == ST25R3916_SPI_MODULE) txt += " (ST25R-SPI)";
        else if (bruceConfigPins.rfidModule == ST25R3916_I2C_MODULE) txt += " (ST25R-I2C)";
#endif
        int selected = loopOptions(localOptions, MENU_TYPE_SUBMENU, txt.c_str());
        if (selected == -1 || selected == (int)localOptions.size() - 1 || returnToMenu) {
            returnToMenu = false;
            return;
        }
    }
}

void RFIDMenu::configMenu() {
    while (true) {
        std::vector<Option> localOptions = {
#if !defined(REMOVE_RFID_HW_INTERFACE)
            {"RFID Module", setRFIDModuleMenu},
#endif
            {"Add MIF Key", addMifareKeyMenu },
            {"Back",        []() {}          },
        };

        int selected = loopOptions(localOptions, MENU_TYPE_SUBMENU, "RFID Config");
        if (selected == -1 || selected == (int)localOptions.size() - 1 || returnToMenu) { return; }
    }
}

void RFIDMenu::drawIcon(float scale) {
    clearIconArea();
    int iconSize = scale * 70;
    int iconRadius = scale * 7;
    int deltaRadius = scale * 10;

    if (iconSize % 2 != 0) iconSize++;

    tft.drawRoundRect(
        iconCenterX - iconSize / 2,
        iconCenterY - iconSize / 2,
        iconSize,
        iconSize,
        iconRadius,
        bruceConfig.priColor
    );
    tft.fillRect(iconCenterX - iconSize / 2, iconCenterY, iconSize / 2, iconSize / 2, bruceConfig.bgColor);

    tft.drawCircle(
        iconCenterX - iconSize / 2 + deltaRadius,
        iconCenterY + iconSize / 2 - deltaRadius,
        iconRadius,
        bruceConfig.priColor
    );

    tft.drawArc(
        iconCenterX - iconSize / 2 + deltaRadius,
        iconCenterY + iconSize / 2 - deltaRadius,
        2.5 * iconRadius,
        2 * iconRadius,
        180,
        270,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
    tft.drawArc(
        iconCenterX - iconSize / 2 + deltaRadius,
        iconCenterY + iconSize / 2 - deltaRadius,
        2.5 * iconRadius + deltaRadius,
        2 * iconRadius + deltaRadius,
        180,
        270,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
    tft.drawArc(
        iconCenterX - iconSize / 2 + deltaRadius,
        iconCenterY + iconSize / 2 - deltaRadius,
        2.5 * iconRadius + 2 * deltaRadius,
        2 * iconRadius + 2 * deltaRadius,
        180,
        270,
        bruceConfig.priColor,
        bruceConfig.bgColor
    );
}
