#ifndef __EVO_DIAG_H__
#define __EVO_DIAG_H__

#ifdef BRUCE_EVOLUTION

#include <Arduino.h>
#include "SerialDevice.h"

/** Returns a single-line runtime memory summary for Serial/CLI diagnostics. */
String evoDiagSummary();

/** Logs the BruceEvolution boot memory telemetry line to Serial. */
void evoDiagLogBoot();

/** Prints the BruceEvolution memory telemetry line to the active SerialDevice. */
void evoDiagPrint(SerialDevice *out);

/**
 * Headless BLE scan used to verify name resolution on hardware.
 * Prints advertisement labels, address types and (for a few unnamed devices)
 * the GATT Device Name / Model / Manufacturer read result.
 */
void evoDiagBleScan(SerialDevice *out, int seconds = 5);

#if !defined(LITE_VERSION)
/**
 * Headless BLE Death run for the Serial CLI. Prints live stats and the final
 * outcome; returns true only when the radio produced a measurable effect.
 * `mode` is a BleDeathMode value (kept as int to avoid pulling the BLE header).
 */
void evoDiagBleDeath(SerialDevice *out, int mode, unsigned long durationMs);
#endif

#endif // BRUCE_EVOLUTION

#endif // __EVO_DIAG_H__