#!/usr/bin/env python3
"""Preview-only spatial design experiment. Run in disposable CI checkout.
Never flash the overlay. Real U8g2, original Ui state logic and boot assets.
"""
from pathlib import Path
import hashlib
p = Path("firmware/Ui.h")
s = p.read_text()
original = s
def section(start, end, content):
    global s
    a = s.index(start)
    b = s.index(end, a)
    s = s[:a] + content + s[b:]
section("  void measures(", "  void drawFirmwareSplash", "  void measures(const SensorSnapshot &sensor, int baseline = 35, bool labels = false) {\n    char air[18] = \"--.-\", rh[18] = \"--.-\";\n    if (sensor.valid && std::isfinite(sensor.temperatureC))\n      snprintf(air, sizeof(air), \"%.1f\", sensor.temperatureC);\n    if (sensor.valid && std::isfinite(sensor.humidityRh))\n      snprintf(rh, sizeof(rh), \"%.1f\", sensor.humidityRh);\n    if (labels) {\n      // Two equal 50px columns, separated by 12px. Units belong to the headings.\n      text(8, 13, 50, \"Aria °C\", u8g2_font_helvR10_tf, Align::Center);\n      text(70, 13, 50, \"Umid. %\", u8g2_font_helvR10_tf, Align::Center);\n      const bool wide = (air[0] && air[1] && air[2] && air[3] && air[4]) ||\n                        (rh[0] && rh[1] && rh[2] && rh[3] && rh[4]);\n      const uint8_t *digits = wide ? u8g2_font_helvB14_tf : u8g2_font_helvB18_tf;\n      text(8, baseline, 50, air, digits, Align::Center, digits);\n      text(70, baseline, 50, rh, digits, Align::Center, digits);\n    } else {\n      char a[24], h[24];\n      snprintf(a, sizeof(a), \"%s°C\", air);\n      snprintf(h, sizeof(h), \"%s%%\", rh);\n      text(8, baseline, 50, a, u8g2_font_helvR10_tf, Align::Center, u8g2_font_helvR10_tf);\n      text(70, baseline, 50, h, u8g2_font_helvR10_tf, Align::Center, u8g2_font_helvR10_tf);\n    }\n  }\n\n")
section("  void drawStandby(", "  // Selection uses", "  void drawStandby(const SensorSnapshot &sensor, const CycleSettings &cycle,\n                   const char *stationIp, bool heaterLocked) {\n    (void)stationIp;\n    measures(sensor, 35, true);\n    char summary[32], time[12];\n    hhmm(time, sizeof(time), static_cast<uint32_t>(cycle.durationMinutes)*60UL, false);\n    snprintf(summary, sizeof(summary), \"%s  %d°C  %s\",\n             cycle.material==MaterialProfile::Manual ? \"Man.\" : MaterialPresets::label(cycle.material),\n             cycle.targetTempC, time);\n    text(8, 56, 112, heaterLocked ? \"Imposta limiti\" :\n         !sensor.valid ? \"Sensore in attesa\" : summary,\n         u8g2_font_helvR10_tf, Align::Center, u8g2_font_helvR10_tf);\n  }\n\n")
section("  // Selection uses", "  void drawSettings", "  void drawSetup(SetupField selected, const CycleSettings &settings) {\n    const char *label = \"Materiale\";\n    const char *page = \"1/3\";\n    char value[24]{};\n    if (selected == SetupField::Profile) {\n      snprintf(value, sizeof(value), \"%s\", MaterialPresets::label(settings.material));\n    } else if (selected == SetupField::Temperature) {\n      label = \"Temperatura\"; page = \"2/3\";\n      snprintf(value, sizeof(value), \"%d °C\", settings.targetTempC);\n    } else {\n      label = \"Durata\"; page = \"3/3\";\n      hhmm(value, sizeof(value), static_cast<uint32_t>(settings.durationMinutes)*60UL, false);\n    }\n    text(8, 13, 82, label, u8g2_font_helvR10_tf);\n    text(99, 13, 21, page, u8g2_font_helvR10_tf, Align::Right);\n    text(8, 38, 112, value, u8g2_font_helvB18_tf, Align::Center, u8g2_font_helvB14_tf);\n    text(8, 56, 62, \"M: avanti\", u8g2_font_helvR10_tf);\n    text(93, 56, 27, \"- / +\", u8g2_font_helvR10_tf, Align::Right);\n  }\n\n")
section("  void drawDrying(", "  void drawSystem", "  void drawDrying(const CycleSettings &settings, const SensorSnapshot &sensor,\n                   uint32_t remainingSeconds, uint8_t fanDutyPercent,\n                   bool heaterLocked, bool heaterOn, uint8_t pulsePhase,\n                   uint8_t waitReason) {\n    (void)settings; (void)fanDutyPercent;\n    (void)heaterOn; (void)pulsePhase; (void)waitReason;\n    measures(sensor, 13);\n    char time[12];\n    hhmm(time, sizeof(time), remainingSeconds, true);\n    text(8, 32, 112, heaterLocked ? \"Riscald. bloccato\" : \"Tempo residuo\",\n         u8g2_font_helvR10_tf, Align::Center);\n    text(8, 56, 112, time, u8g2_font_helvB24_tf,\n         Align::Center, u8g2_font_helvB24_tf);\n  }\n\n")
section("  void drawCooling(", "  void drawComplete", "  void drawCooling(const SensorSnapshot &sensor, uint32_t seconds,\n                   uint8_t fanDutyPercent, bool completed) {\n    text(8, 13, 112, completed ? \"Raffreddamento\" : \"Raffr. dopo STOP\",\n         u8g2_font_helvR10_tf, Align::Center);\n    char line[32];\n    snprintf(line, sizeof(line), \"%02lu:%02lu\",\n             static_cast<unsigned long>(seconds/60UL),\n             static_cast<unsigned long>(seconds%60UL));\n    text(8, 38, 112, line, u8g2_font_helvB24_tf, Align::Center, u8g2_font_helvB24_tf);\n    if (sensor.valid && std::isfinite(sensor.temperatureC))\n      snprintf(line, sizeof(line), \"%.1f°C    Fan %u%%\", sensor.temperatureC, fanDutyPercent);\n    else snprintf(line, sizeof(line), \"Fan %u%%\", fanDutyPercent);\n    text(8, 56, 112, line, u8g2_font_helvR10_tf, Align::Center);\n  }\n\n")
section("  void drawComplete(", "  static const char *faultText", "  void drawComplete(const SensorSnapshot &sensor, bool csvReady, bool csvSaveFailed) {\n    text(8, 15, 112, \"Ciclo terminato\", u8g2_font_helvB12_tf, Align::Center);\n    measures(sensor, 36);\n    text(8, 56, 112, csvSaveFailed ? \"Errore CSV\" :\n         (csvReady ? \"CSV OK  -  ON/OFF\" : \"Salvataggio CSV\"),\n         u8g2_font_helvR10_tf, Align::Center);\n  }\n\n")
# Settings: one heading instead of two, same six editable fields.
s = s.replace('label="Aria allarme max"', 'label="Aria max"')
s = s.replace('label="NTC allarme max"', 'label="NTC max"')
s = s.replace('    title("Impostazioni", page);\n', '')
s = s.replace('    text(3, 25, 122, label, u8g2_font_7x13_tf, Align::Center);\n    text(3, 48, 122, value,', '    text(4, 13, 94, label, u8g2_font_helvB10_tf);\n    text(100, 13, 24, page, u8g2_font_6x10_tf, Align::Right);\n    text(4, 38, 120, value,')
s = s.replace('    text(3, 62, 122, "M lungo: salva"', '    text(4, 56, 120, "M lungo: salva"')
# Technical screen: target and control status moved here from the sparse main drying view.
s = s.replace('    title("Diagnostica");\n', '')
s = s.replace('text(3, 25, 122, line);', 'text(4, 13, 120, line);')
s = s.replace('text(3, 37, 122, line);', 'text(4, 27, 120, line);')
s = s.replace('"Aria max %d°C", settings.thermal.airFaultC', '"Set%d° Max%d°", settings.cycle.targetTempC, settings.thermal.airFaultC')
s = s.replace('text(3, 49, 122, line);', 'text(4, 42, 120, line);')
s = s.replace('text(3, 62, 58, line, u8g2_font_6x10_tf);', 'text(4, 56, 55, line, u8g2_font_6x10_tf);')
s = s.replace('text(62, 62, 63, heatStatus', 'text(61, 56, 63, heatStatus')
# Setup AP: 4 rows, no strings at the very edge.
s = s.replace('title("Configura Wi-Fi");', 'text(4, 13, 120, "Configura Wi-Fi", u8g2_font_helvB10_tf);')
s = s.replace('text(3, 26, 122, ssid, u8g2_font_7x13_tf);', 'text(4, 27, 120, ssid, u8g2_font_7x13_tf);')
s = s.replace('text(3, 40, 122, "Password", u8g2_font_7x13_tf);\n    text(3, 53, 122, password, u8g2_font_7x13B_tf);', 'char key[40];\n    snprintf(key, sizeof(key), "PW: %s", password);\n    text(4, 42, 120, key, u8g2_font_7x13_tf);')
s = s.replace('text(3, 63, 122, "192.168.4.1", u8g2_font_6x10_tf);', 'text(4, 56, 120, "192.168.4.1", u8g2_font_7x13_tf);')
# Fault: keep all actual information, with consistent margins.
s = s.replace('display_.drawRBox(2, 1, 124, 15, 2);', 'display_.drawRBox(4, 3, 120, 14, 2);')
s = s.replace('text(3, 12, 122, "ALLARME - RISC. OFF"', 'text(5, 14, 118, "ALLARME - RISC. OFF"')
s = s.replace('text(3, 29, 122, faultText', 'text(4, 30, 120, faultText')
s = s.replace('text(3, 45, 122, line, u8g2_font_7x13_tf, Align::Center);', 'text(4, 43, 120, line, u8g2_font_7x13_tf, Align::Center);')
s = s.replace('text(3, 62, 122, "M: silenzia"', 'text(4, 57, 120, "M: silenzia"')
# Shared typeface and common 8px safe area for the study. Keep the base firmware unchanged.
s = s.replace('text(4, 13, 94, label, u8g2_font_helvB10_tf);', 'text(8, 13, 82, label, u8g2_font_helvR10_tf);')
s = s.replace('text(100, 13, 24, page, u8g2_font_6x10_tf, Align::Right);', 'text(99, 13, 21, page, u8g2_font_helvR10_tf, Align::Right);')
s = s.replace('text(4, 38, 120, value,', 'text(8, 38, 112, value,')
s = s.replace('text(4, 56, 120, "M lungo: salva", u8g2_font_7x13_tf', 'text(8, 56, 112, "M lungo: salva", u8g2_font_helvR10_tf')
s = s.replace('text(4, 13, 120, line);', 'text(8, 13, 112, line, u8g2_font_helvR10_tf);')
s = s.replace('text(4, 27, 120, line);', 'text(8, 27, 112, line, u8g2_font_helvR10_tf);')
s = s.replace('text(4, 42, 120, line);', 'text(8, 42, 112, line, u8g2_font_helvR10_tf);')
s = s.replace('text(4, 56, 55, line, u8g2_font_6x10_tf);', 'text(8, 56, 50, line, u8g2_font_helvR10_tf);')
s = s.replace('text(61, 56, 63, heatStatus', 'text(66, 56, 54, heatStatus')
s = s.replace('display_.drawRBox(4, 3, 120, 14, 2);', 'display_.drawRBox(8, 4, 112, 14, 2);')
s = s.replace('text(5, 14, 118, "ALLARME - RISC. OFF"', 'text(9, 14, 110, "ALLARME - RISC. OFF"')
s = s.replace('text(4, 30, 120, faultText', 'text(8, 31, 112, faultText')
s = s.replace('text(4, 43, 120, line,', 'text(8, 44, 112, line,')
s = s.replace('text(4, 57, 120, "M: silenzia"', 'text(8, 57, 112, "M: silenzia"')
s = s.replace('u8g2_font_7x13B_tf', 'u8g2_font_helvB10_tf')
s = s.replace('u8g2_font_7x13_tf', 'u8g2_font_helvR10_tf')
s = s.replace('u8g2_font_6x10_tf', 'u8g2_font_helvR10_tf')
assert s != original
assert 'void drawStandby' in s and 'void drawDrying' in s
print("STUDY base Ui.h sha256", hashlib.sha256(original.encode()).hexdigest())
print("STUDY overlay Ui.h sha256", hashlib.sha256(s.encode()).hexdigest())
p.write_text(s)
