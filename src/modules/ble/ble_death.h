#ifndef BLE_DEATH_H
#define BLE_DEATH_H
#if !defined(LITE_VERSION)

#include <NimBLEDevice.h>
#include <WString.h>
#include <vector>

// BLE Death Attack: a coordinated set of techniques that disrupt BLE links
// around the device. Every mode is a real, measurable action:
//
//   SWEEP        2.4 GHz carrier sweep over the three advertising channels.
//                Blocks new discoveries and connection setup nearby.
//   LINK_DROP    Connect to a chosen device, then kill the link while keeping
//                the peer from re-accepting quickly (a real "drop").
//   FLOOD        Repeated connection requests toward a target so its link layer
//                is busy and its radio spends time answering instead of serving.
//   MASS         LINK_DROP + FLOOD against every device from a fresh scan.
//   BLOCK        Sustained campaign for the whole run: grab the link, drop it,
//                and immediately try again so the peer never settles into a
//                usable session with anyone nearby.
//
// Honesty rules: nothing here claims "device crashed". A drop is reported when
// the peer stops responding to a connect attempt, and a sweep is reported with
// the measured packet error rate, not a slogan.

enum BleDeathMode {
    BLE_DEATH_SWEEP = 0,
    BLE_DEATH_LINK_DROP,
    BLE_DEATH_FLOOD,
    BLE_DEATH_MASS,
    // Sustained campaign: repeatedly take the link away and keep the peer's
    // connection-accept path busy, so it cannot settle into a usable session
    // with anybody nearby for the whole run.
    BLE_DEATH_BLOCK,
};

struct BleDeathStats {
    uint32_t attempts = 0;      // connection attempts issued
    uint32_t connects = 0;      // attempts the peer accepted
    uint32_t drops = 0;         // links we terminated after connecting
    uint32_t failures = 0;      // attempts the peer refused or timed out
    uint32_t sweepBursts = 0;   // carrier dwell periods completed
    uint32_t targetCount = 0;   // devices selected for MASS
    unsigned long startMs = 0;
};

// True when an NRF24 module is present; SWEEP and the carrier part of the other
// modes need it. LINK_DROP/FLOOD degrade to pure BLE when it is missing.
bool bleDeathHasJammer();

// Runs one mode against `targets` (ignored by SWEEP). `durationMs` caps the run;
// Esc aborts early. Returns true only when the mode did what it claims.
bool bleDeathRun(BleDeathMode mode, const std::vector<NimBLEAddress> &targets, unsigned long durationMs);

// Convenience entry used by the BLE Suite menu: scans if `targets` is empty.
bool bleDeathRunInteractive(BleDeathMode mode, unsigned long durationMs);

// Headless variant for the Serial CLI: no menu, no screen, same return value.
bool bleDeathRunHeadless(BleDeathMode mode, const std::vector<NimBLEAddress> &targets, unsigned long durationMs);

// Live stats for the UI. Safe to read while a run is in progress.
BleDeathStats bleDeathGetStats();

#endif
#endif // BLE_DEATH_H
