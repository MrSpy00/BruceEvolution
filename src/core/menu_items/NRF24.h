#ifndef __NRF24_MENU_H__
#define __NRF24_MENU_H__

#include <MenuItemInterface.h>

#ifdef BRUCE_EVOLUTION
// Power-stability profile picker (capacitor fitted vs. no capacitor).
// Declared as a free function so the menu lambda can call it.
void nrf24PowerProfileMenu();
#endif

class NRF24Menu : public MenuItemInterface {
public:
    NRF24Menu() : MenuItemInterface("NRF24") {}

    void optionsMenu(void);
    void configMenu(void);
    void drawIcon(float scale);
    bool hasTheme() { return bruceConfig.theme.nrf; }
    const String& themePath() override { return bruceConfig.theme.paths.nrf; }
};

#endif
