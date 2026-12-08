#if !defined(LITE_VERSION)
#include "nrf_jammer_api.h"
#include "core/display.h"
#include "modules/ble/BLE_Suite.h"
#include "nrf_jammer.h"
#include <RF24.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static bool nrf24Initialized = false;
static bool bleJammingActive = false;
static BLEJamMode currentMode = BLE_JAM_ADV_CHANNELS;
static rf24_pa_dbm_e currentPowerLevel = RF24_PA_MAX;
static unsigned long lastChannelHop = 0;
static int currentChannelIndex = 0;
static int targetChannel = 0;
static bool isHopping = false;
static unsigned long jamStartTime = 0;

// BLE advertising channels 37/38/39 sit at 2402/2426/2480 MHz. The nRF24 tunes
// to 2400 + channel MHz, so the numbers here must be RF24 channel indices, not
// BLE channel indices. Using {37,38,39} put the carrier on 2437-2439 MHz — the
// middle of the data band — and left every advertising channel untouched, which
// is why "Sweep" reported bursts while the target never noticed anything.
static byte bleAdvertisingChannels[] = {2, 26, 80};
static byte bleDataChannels[] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18,
                                 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36};

bool isNRF24Available() {
    if (nrf24Initialized) {
        // A module that browned out or lost a jumper mid-session must not keep
        // reporting ACTIVE. One register read is cheap; a frozen carrier is not.
        if (CHECK_NRF_SPI(nrf_setMode()) && !NRFradio.isChipConnected()) {
            nrf24Initialized = false;
        }
        return nrf24Initialized;
    }

    NRF24_MODE mode = nrf_setMode();
    if (nrf_start(mode)) {
        if (CHECK_NRF_SPI(mode)) {
            // Use the selected profile, never a blind PA_MAX: a capacitor-less
            // PA+LNA module at max power is the exact case that resets the board.
#ifdef BRUCE_EVOLUTION
            NRFradio.setPALevel(nrf24PowerLevel());
#else
            NRFradio.setPALevel(RF24_PA_MAX);
#endif
            NRFradio.setAddressWidth(3);
            NRFradio.setPayloadSize(2);
#ifdef BRUCE_EVOLUTION
            NRFradio.setDataRate(nrf24DataRate());
#else
            NRFradio.setDataRate(RF24_2MBPS);
#endif
        }
        nrf24Initialized = true;
    }
    return nrf24Initialized;
}

bool startBLEJammer(BLEJamMode mode, int param) {
    if (!isNRF24Available()) return false;
    currentMode = mode;
    NRF24_MODE nrfMode = nrf_setMode();
    if (!CHECK_NRF_SPI(nrfMode)) return false;

#ifdef BRUCE_EVOLUTION
    // Respect the power profile unless a caller explicitly overrode the level.
    // A capacitor-less module on PA_MAX is the exact case that reboots the board.
    currentPowerLevel = nrf24PowerLevel();
#endif

    switch (mode) {
        case BLE_JAM_ADV_CHANNELS:
            NRFradio.startConstCarrier(currentPowerLevel, bleAdvertisingChannels[0]);
            isHopping = false;
            break;
        case BLE_JAM_ALL_CHANNELS:
            NRFradio.startConstCarrier(currentPowerLevel, 0);
            isHopping = false;
            break;
        case BLE_JAM_TARGET_CHANNEL:
            if (param >= 0 && param <= 39) {
                targetChannel = param;
                NRFradio.startConstCarrier(currentPowerLevel, targetChannel);
                isHopping = false;
            }
            break;
        case BLE_JAM_HOP_ADV:
            NRFradio.startConstCarrier(currentPowerLevel, bleAdvertisingChannels[0]);
            isHopping = true;
            currentChannelIndex = 0;
            break;
        case BLE_JAM_HOP_ALL:
            NRFradio.startConstCarrier(currentPowerLevel, 0);
            isHopping = true;
            currentChannelIndex = 0;
            break;
        case BLE_JAM_CONNECT_ATTACK:
            // This mode never programmed a carrier, yet the function went on to
            // set bleJammingActive = true, so any caller would have believed the
            // band was jammed while the PA was idle. Park it on an advertising
            // channel instead of lying about it.
            NRFradio.startConstCarrier(currentPowerLevel, bleAdvertisingChannels[0]);
            isHopping = false;
            jamStartTime = millis();
            break;
    }

    bleJammingActive = true;
    jamStartTime = millis();
    return true;
}

void updateBLEJammer() {
    if (!bleJammingActive) return;
#ifdef BRUCE_EVOLUTION
    // Low-sag mode stretches the hop interval so the rail recovers between
    // bursts; a capacitor-backed module keeps the original 100 ms cadence.
    unsigned long hopInterval = nrf24LowSagMode() ? 180 : 100;
#else
    unsigned long hopInterval = 100;
#endif
    if (isHopping && (millis() - lastChannelHop > hopInterval)) {
        byte *channels = NULL;
        int channelCount = 0;
        if (currentMode == BLE_JAM_HOP_ADV) {
            channels = bleAdvertisingChannels;
            channelCount = 3;
        } else if (currentMode == BLE_JAM_HOP_ALL) {
            if (currentChannelIndex < 36) {
                channels = bleDataChannels;
                channelCount = 36;
            } else {
                channels = bleAdvertisingChannels;
                channelCount = 3;
            }
        }
        if (channels && channelCount > 0) {
            currentChannelIndex = (currentChannelIndex + 1) % channelCount;
            uint8_t ch = channels[currentChannelIndex];
            // FIX: Full power cycle required for reliable channel changes.
            // Bare setChannel() during active CW leaves the PLL in an
            // undefined state on many PA+LNA modules — carrier freezes
            // or stops after the first hop.
            NRFradio.stopConstCarrier();
            delayMicroseconds(500);
            NRFradio.powerDown();
            delayMicroseconds(500);
            NRFradio.powerUp();
            delayMicroseconds(200);
            NRFradio.setChannel(ch);
            // Re-apply settings — power cycle clears radio registers
            NRFradio.setPALevel(currentPowerLevel);
#ifdef BRUCE_EVOLUTION
            NRFradio.setDataRate(nrf24DataRate());
#else
            NRFradio.setDataRate(RF24_2MBPS);
#endif
            NRFradio.setAddressWidth(3);
            NRFradio.setPayloadSize(2);
            NRFradio.startConstCarrier(currentPowerLevel, ch);
            lastChannelHop = millis();
        }
    }
}

void stopBLEJammer() {
    if (!bleJammingActive) return;
    NRF24_MODE mode = nrf_setMode();
    if (CHECK_NRF_SPI(mode)) {
        NRFradio.stopConstCarrier();
        NRFradio.powerDown(); // FIX: explicit power-down for clean shutdown
    }
    bleJammingActive = false;
    isHopping = false;
    currentChannelIndex = 0;
}

bool isBLEJammingActive() { return bleJammingActive; }

int getCurrentBLEChannel() {
    if (!bleJammingActive) return -1;
    if (currentMode == BLE_JAM_TARGET_CHANNEL) return targetChannel;
    if (isHopping) {
        if (currentMode == BLE_JAM_HOP_ADV && currentChannelIndex < 3) {
            return bleAdvertisingChannels[currentChannelIndex];
        } else if (currentMode == BLE_JAM_HOP_ALL) {
            if (currentChannelIndex < 36) {
                return bleDataChannels[currentChannelIndex];
            } else {
                return bleAdvertisingChannels[currentChannelIndex - 36];
            }
        }
    }
    return -1;
}

void setBLEJammingPower(int powerLevel) {
    rf24_pa_dbm_e paLevel = RF24_PA_MIN;
    if (powerLevel == 0) paLevel = RF24_PA_MIN;
    else if (powerLevel == 1) paLevel = RF24_PA_LOW;
    else if (powerLevel == 2) paLevel = RF24_PA_HIGH;
    else if (powerLevel == 3) paLevel = RF24_PA_MAX;
    else return;

    currentPowerLevel = paLevel;
    if (bleJammingActive) {
        stopBLEJammer();
        startBLEJammer(currentMode, targetChannel);
    }
}

bool jamBLEChannel(int channel) {
    if (channel < 0 || channel > 39) return false;
    return startBLEJammer(BLE_JAM_TARGET_CHANNEL, channel);
}

bool jamBLEAdvertisingChannels() { return startBLEJammer(BLE_JAM_ADV_CHANNELS); }

bool jamBLEConnectionChannel(NimBLEAddress target) { return startBLEJammer(BLE_JAM_ADV_CHANNELS); }

bool jamDuringConnect(NimBLEAddress target) {
    if (!isNRF24Available()) return false;
    startBLEJammer(BLE_JAM_ADV_CHANNELS);
    String connectionMethod = "";
    NimBLEClient *pClient = attemptConnectionWithStrategies(target, connectionMethod);
    stopBLEJammer();
    if (pClient) {
        pClient->disconnect();
        NimBLEDevice::deleteClient(pClient);
        return true;
    }
    return false;
}
#endif
