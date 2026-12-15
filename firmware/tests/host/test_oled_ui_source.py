#!/usr/bin/env python3
"""UI8 host source contract. No ESP32 or heater; actual font compile is CI."""
from pathlib import Path
root = Path(__file__).resolve().parents[3]
ui = (root / "firmware/Ui.h").read_text()
app = (root / "firmware/firmware.ino").read_text()
for token in (
    'header("SLEWFORM")', 'header("IMPOSTA CICLO")',
    'header("ESSICCAZIONE"', 'header("IMPOSTAZIONI"',
    'header("DIAGNOSTICA")', 'header("RAFFREDDAMENTO")',
    '"CICLO TERMINATO"', '"! ALLARME / HEAT OFF"',
    'u8g2_font_9x18B_tf', 'display_.getUTF8Width(value)',
    '118UL*elapsed/total', 'remainingSeconds, true',
    'settings.thermal.ntcRearmC', 'settings.thermal.ntcPauseC',
    'settings.thermal.ntcFaultC', 'settings.thermal.airFaultC',
    'HeaterProductAir::Fault::HeaterTooHot', 'HeaterProductAir::Fault::AirTooHot',
    'HeaterProductAir::Fault::FanLost: return "VENTOLA / WATCHDOG"',
    'state == AppState::Fault', 'state != AppState::Drying && coolingSecondsLeft > 0',
    'if (coolingSecondsLeft > 0)', 'else\n          drawComplete',
):
    assert token in ui, token
for obsolete in ('NTC90/85', 'SANWA NEXT', 'SANWA: CHECK FALL', 'ATTENDED AIR40-55',
                 'HOT AIR', 'TEST COMPLETE'):
    assert obsolete not in ui, obsolete
assert 'ui.updateSleep(nowMs, appState, safety.coolingRequired(nowMs))' in app
assert 'csvFinalSavedThisRun, csvSaveFailed,' in app
assert 'safety.coolingRequired(nowMs)) return;' in app
assert 'buzzer.tryPlaySanwaReminder(nowMs)' not in app
assert 'sanwaReminder.consume(nowMs);' in app
assert 'safety.completeUserCycle(nowMs)' in app
assert 'else if (next != AppState::Drying)\n    safety.stop();' in app
assert 'buzzer.playStartup(millis());' in app
assert 'buzzer.playComplete(nowMs);' in app
assert 'buzzer.playCommissionFaultOnce(nowMs);' in app
print("PASS UI8 presentation contract: actual values, live fault mapping, cooldown, no obsolete prompts; no physical test")

# Typography regression: no miniature fonts or fallback to 5x8.
assert 'u8g2_font_6x13B_tf' in ui
assert 'u8g2_font_9x18B_tf' in ui
assert 'u8g2_font_5x8' not in ui and 'u8g2_font_helv' not in ui
assert 'right[0] ? 77 : 122' in ui
