# Filament Dryer Monitor

> **STOP: this is NOT the current firmware branch.** For the complete device firmware (UI10, presets, thermal thresholds, telemetry), open [`develop → firmware`](https://github.com/alessandrocardelli/filament-dryer-monitor/tree/develop/firmware) and use `firmware/firmware.ino` in Arduino IDE. Do not upload the main reference for ordinary development.

ESP32 controller for eSUN eBOX Lite. **`main` is the non-heating SAFE BRING-UP reference; its heater output remains locked OFF.**

Current development continues exclusively on [`develop`](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/develop/docs/PROJECT_STATE.md). Read that branch's [PROJECT_STATE](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/develop/docs/PROJECT_STATE.md) for current source, physical evidence, installed-image uncertainty and unresolved qualification, and [TODO](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/develop/docs/TODO.md) for its priority. The experimental branch is HEATER-capable and is not an autonomous-use approval. No experimental code is integrated here.

Main's local menu, cycle timer, settings, branding and recorded peripheral bring-up remain available. Read [AGENTS](AGENTS.md), [main state](docs/PROJECT_STATE.md), [decisions](docs/DECISIONS.md), [firmware](firmware/README.md), [assembly](docs/ASSEMBLY.md) and [buck design](docs/BUCK_L7987L_DESIGN.md).

The former detailed README is preserved in the [historical snapshot](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/5a805d7ed5a74a13dc89a412c7981aae5ce8958b/README.md). Its N8580 upload/next-test instructions are superseded by the active branch's state; do not execute them as a current plan. D020 belongs to a deliberate future hardware revision; the series TCO must not be bypassed (D029; see develop for latest replacement report).
