# One priority — diagnose Wi-Fi reconnection and AP recovery

Second loaded PLA+ AIR50/120min CSV received 10 Dec: first target91min20s; three AIR thermostat OFF at50.00–50.02°C and ON at48.98–48.99°C; no logged faults, normal timer/cooldown. NTC max107.02°C, duty95.52%. End AH21.39g/m³ vs previous26.07; silica setup unconfirmed, starting moisture differed. [Raw](evidence/thermal/2026-12-10-PLAplus-AIR50-second-raw.csv), [analysis](THERMAL_EXPERIMENT_LEDGER.md#10-december-2026--second-loaded-pla-air50-run). Prior 7 Dec Wi-Fi reconnection/AP failure and CSV recovery after reboot remain unresolved; no new network observations.

**Next:** inspect NetworkService.h and network/telemetry lifecycle; reproduce disconnect/reconnect with heater OFF, identify AP/STA/mDNS recovery fault and correct it on existing experiment branch with tests. Verify CSV persistence and control/safety unchanged. No new thermal limits or automatic heater enable.

**Deferred:** electronics/TCO/material margin and longer loaded drying effectiveness. AIR50 thermostat observed; no identical repeat required. No repeat J7 calibration, no heater-contact Sanwa reinstatement. Main remains heater-OFF.
