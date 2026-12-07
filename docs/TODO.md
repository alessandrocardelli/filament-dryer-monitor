# One priority — diagnose Wi-Fi reconnection and AP recovery

7 Dec loaded PLA+ AIR50/120min completed: AIR max49.23°C, NTC107.21°C, 7194s uninterrupted commanded heating, no pauses/faults; normal cooldown. RH56.09→32.65%, derived AH9.09→26.07g/m³. [Original CSV](evidence/thermal/2026-12-07-PLAplus-AIR50-UI6-raw.csv), [analysis](THERMAL_EXPERIMENT_LEDGER.md#7-december-2026--loaded-pla-air50-two-hour-run). Wi-Fi disconnected, OLED showed Go to 192.168.4.1, AP connection unsuccessful; CSV recovered after reboot. No root cause established.

**Next:** inspect NetworkService.h and network/telemetry lifecycle; reproduce disconnect/reconnect with heater OFF, identify AP/STA/mDNS recovery fault and correct it on existing experiment branch with tests. Verify CSV persistence and control/safety unchanged. No new thermal limits or automatic heater enable.

**Deferred:** reachable AIR closed-loop physical test, electronics/TCO/material margin and longer loaded drying effectiveness. No repeat J7 calibration, no heater-contact Sanwa reinstatement. No NTC increase justified at full duty. Main remains heater-OFF.
