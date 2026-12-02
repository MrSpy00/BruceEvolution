# BruceEvolution Custom Modules (`src/modules/custom/`)

Custom modules, diagnostics, and hardware extensions specific to **BruceEvolution** live in this directory to keep upstream `BruceDevices/firmware` files clean and minimize merge conflicts when rebasing or cherry-picking upstream updates.

## Conventions

1. **Feature-gate with `#ifdef BRUCE_EVOLUTION`:**
   Wrap module implementations and upstream integration hooks in `#ifdef BRUCE_EVOLUTION` so the stock `[env:m5stack-sticks3]` environment remains 100% unmodified and buildable as a clean baseline.
2. **Self-contained files:**
   Place each feature in its own `<module>.h` / `<module>.cpp` pair inside `src/modules/custom/`. PlatformIO compiles everything under `src/` automatically via `build_src_filter = +<*>`.
3. **Minimal upstream touchpoints:**
   Only add single-line `#ifdef BRUCE_EVOLUTION` hooks in upstream files (e.g. `src/main.cpp` for boot hooks, `src/core/serial_commands/util_commands.cpp` for CLI commands, or `src/core/menu_items/` for UI entries).
4. **Memory discipline:**
   Never place ISR- or DMA-accessed buffers in PSRAM (`MALLOC_CAP_SPIRAM`). Keep read-only lookup tables `static constexpr` in Flash `.rodata`, and verify internal DRAM impact using `pio run` + `evo_mem` over Serial.

## Included Modules

- `evo_diag.h` / `evo_diag.cpp` — Boot-time and CLI (`evo_mem`) memory telemetry reporting `FreeHeap`, `MaxAlloc`, `DMAFree`, `DMABlk`, and `FreePSRAM`.
