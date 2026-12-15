# One priority — diagnose Wi-Fi reconnection and AP recovery

Six-hour AIR50 CSV received 15 Dec: first target89min33s; 26 thermostat OFF/ON pairs, max AIR50.03°C, nominal NTC106.42°C, commanded duty86.25%, no logged faults, normal timer/cooldown. Same-temperature AH23.04→20.02g/m³ after peak at104min; no demonstrated dry endpoint. [Raw](evidence/thermal/2026-12-15-PLAplus-AIR50-6h-raw.csv), [analysis](THERMAL_EXPERIMENT_LEDGER.md#15-december-2026--six-hour-air50-loaded-cycle). Operator reports silica not weighed, SANWA compartment air follows chamber AIR (~50°C), no Wi-Fi problems during six-hour run. Exact silica setup and component temperatures unknown. Prior 7 Dec Wi-Fi reconnection/AP failure and CSV recovery after reboot remain unresolved: absence of failure in this run does not demonstrate recovery after a deliberate disconnection.

**Next:** inspect NetworkService.h and network/telemetry lifecycle; reproduce disconnect/reconnect with heater OFF, identify AP/STA/mDNS recovery fault and correct it on existing experiment branch with tests. Verify CSV persistence and control/safety unchanged. No new thermal limits or automatic heater enable.

**Deferred:** electronics/TCO/material margin, quantitative drying endpoint. Six-hour AIR50 regulation observed; no identical repeat required. No repeat J7 calibration, no heater-contact Sanwa reinstatement. Main remains heater-OFF.
