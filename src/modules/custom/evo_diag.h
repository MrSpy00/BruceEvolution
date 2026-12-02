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

#endif // BRUCE_EVOLUTION

#endif // __EVO_DIAG_H__
