#ifndef BLE_DEATH_H
#define BLE_DEATH_H
#if !defined(LITE_VERSION)

#include <NimBLEDevice.h>
#include <WString.h>
#include <vector>

// BLE Death Attack: techniques that disrupt BLE links around the device.
//
//   SWEEP        nRF24 carrier on the three advertising channels
//                (2402/2426/2480 MHz). Requires an nRF24 module.
//   LINK_DROP    Connect to a chosen device and HOLD its connection slot for the
//                run, so its real host cannot reach it. This is connection
//                hogging, not killing a link owned by a third device: standard
//                BLE cannot tear down a connection it did not open.
//   FLOOD        Repeated connection requests toward a target, which keeps its
//                link layer busy answering instead of serving its host.
//   MASS         LINK_DROP + FLOOD against every device from a fresh scan.
//   BLOCK        Sustained LINK_DROP campaign for the whole run.
//
// Honesty rules: nothing here claims "device crashed". A run is reported green
// only when a peer actually accepted a connection (or, for SWEEP, when the
// carrier was verifiably on air). Without an nRF24 module, LW/MASS/FLOOD are a
// BLE churn loop and the result screen says so.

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
