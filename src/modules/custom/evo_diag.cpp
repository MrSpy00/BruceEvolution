#include "evo_diag.h"

#ifdef BRUCE_EVOLUTION

#include <esp_heap_caps.h>

String evoDiagSummary() {
    char buf[160];
    snprintf(
        buf,
        sizeof(buf),
        "[BruceEvolution] v%s | FreeHeap=%u MaxAlloc=%u DMAFree=%u DMABlk=%u FreePSRAM=%u",
        BRUCE_VERSION,
        (unsigned)ESP.getFreeHeap(),
        (unsigned)ESP.getMaxAllocHeap(),
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_DMA),
        (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA),
        (unsigned)ESP.getFreePsram()
    );
    return String(buf);
}

void evoDiagLogBoot() { Serial.println(evoDiagSummary()); }

void evoDiagPrint(SerialDevice *out) {
    if (out) { out->println(evoDiagSummary()); }
}

#endif // BRUCE_EVOLUTION
