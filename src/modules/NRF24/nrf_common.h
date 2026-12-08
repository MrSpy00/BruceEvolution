#ifndef __NRF_COMMON_H
#define __NRF_COMMON_H
#include <RF24.h>
#include <globals.h>

enum NRF24_MODE {
    NRF_MODE_DISABLED, // 0b00
    NRF_MODE_SPI,      // 0b01
    NRF_MODE_UART,     // 0b10
    NRF_MODE_BOTH      // 0b11
};
#define CHECK_NRF_SPI(mode) (mode & NRF_MODE_SPI)
#define CHECK_NRF_UART(mode) (mode & NRF_MODE_UART)
#define CHECK_NRF_BOTH(mode) (mode == NRF_MODE_BOTH)

extern RF24 NRFradio;
extern HardwareSerial NRFSerial; // Uses UART2 for External NRF's

NRF24_MODE nrf_setMode();

bool nrf_start(NRF24_MODE mode);

void nrf_info();

// --- Power stability profile -------------------------------------------------
// Pulse current is what kills a PA+LNA module: at TX the amp draws a spike that
// a decoupling capacitor is supposed to absorb. Without the capacitor the spike
// collapses the 3V3 rail, the ESP32 browns out and the board reboots mid-attack.
// The profile below trades transmit power and hop speed for a stable rail, so a
// module with no capacitor still works — just with less range.
//
// All three helpers read bruceConfig.nrf24PowerProfile, so every NRF24 feature
// (jammer, spectrum, Death Sweep) reacts to the same setting.
// BruceEvolution only; the stock environment builds without these symbols.

#ifdef BRUCE_EVOLUTION
#include "SerialDevice.h"
// True when the user selected the no-capacitor (low-sag) profile.
bool nrf24LowSagMode();

// Transmit power level that matches the profile.
rf24_pa_dbm_e nrf24PowerLevel();

// Data rate that matches the profile: 250 kbps in no-capacitor mode (a longer
// airtime spreads the current draw), 2 Mbps otherwise.
rf24_datarate_e nrf24DataRate();

// Milliseconds to dwell on a channel before hopping. The low-sag profile waits
// longer so the rail can recover between bursts instead of stacking spikes.
uint16_t nrf24HopDwellMs();

// Small settling delay after enabling the carrier, before the first hop.
void nrf24BeginCarrier(uint8_t channel);

// Called when a TX-time reset is suspected (module vanished after a burst).
// Returns true when the radio came back and the caller may continue.
bool nrf24RecoverAfterBrownout();

// Prints active NRF24 pin config, SPI bus identity, and raw register probe
// bytes at 2 MHz and 500 kHz so wiring/power/MISO faults are isolated quickly.
void nrfDiagPrint(SerialDevice *out);
#endif

#endif
