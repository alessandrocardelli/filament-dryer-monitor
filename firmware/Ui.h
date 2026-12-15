#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include "AppConfig.h"
#include "AppTypes.h"
#include "FirmwareBuild.h"
#include "HeaterPulseCommissioning.h"
#include "HeaterProductAir.h"
#include "HeaterStep07GuardTrial.h"
#include "HeaterStep09AirFeedback.h"
#include "assets/slewform/slewform_animation_compact.h"

class Ui {
 public:
  explicit Ui(U8G2 &display) : display_(display) {}

  void begin(uint32_t nowMs) {
    display_.setI2CAddress(AppConfig::kOledAddress << 1);
    // initDisplay() leaves the SSD1309 in power-save mode, unlike begin().
    // Write the first complete emblem frame before allowing it to illuminate.
    display_.initDisplay();
    display_.clearBuffer();
    drawSplash(0);  // The static crown/trunk only; no root pixels yet.
    display_.sendBuffer();
    display_.setContrast(180);
    display_.setPowerSave(0);
    awake_ = true;
    lastBootStage_ = 0;
    lastInteractionMs_ = nowMs;
    lastRenderMs_ = nowMs;
  }

  void noteInteraction(uint32_t nowMs) { lastInteractionMs_ = nowMs; }

  bool wakeAndConsumeIfSleeping(uint32_t nowMs) {
    if (awake_) return false;
    display_.setPowerSave(0);
    awake_ = true;
    lastInteractionMs_ = nowMs;
    lastRenderMs_ = 0;
    return true;
  }

  void updateSleep(uint32_t nowMs, AppState state, bool cooling = false) {
    if (!awake_ || state != AppState::Standby || cooling) return;
    if ((nowMs - lastInteractionMs_) >= AppConfig::kDisplaySleepMs) {
      display_.setPowerSave(1);
      awake_ = false;
    }
  }

  // Returns true only after the solo wordmark has been sent AND revealed.
  // The caller starts the chime after this returns, avoiding an audio lead
  // during the ~100 ms full-frame I2C transfer.
  bool render(uint32_t nowMs, AppState state, SetupField setupField,
              SettingsField settingsField,
              const PersistentSettings &settings,
              const SensorSnapshot &sensor, const NtcSnapshot &ntc,
              uint32_t remainingSeconds, uint8_t fanDutyPercent,
              bool technicalPage = false, uint32_t bootElapsedMs = 0,
              bool heaterLocked = true, bool heaterOn = false,
              uint8_t pulsePhase = 0, uint8_t pulsesDone = 0,
              uint8_t pulseFault = 0,
              const char *apName = nullptr,
              const char *apPassword = nullptr,
              const char *stationIp = nullptr,
              uint32_t coolingSecondsLeft = 0,
              bool csvReady = false, bool csvSaveFailed = false,
              uint8_t waitReason = 0,
              bool sanwaReminderActive = false,
              uint32_t sanwaSecondsUntilNext = 0,
              bool sanwaPostStop = false) {
    // Faults and mandatory post-heat cooling must not be hidden by sleep.
    if (!awake_ && (state == AppState::Fault ||
        (state != AppState::Drying && coolingSecondsLeft > 0))) {
      display_.setPowerSave(0);
      awake_ = true;
      lastRenderMs_ = 0;
    }
    if (!awake_) return false;
    (void)pulsesDone;
    (void)sanwaReminderActive;
    (void)sanwaSecondsUntilNext;
    (void)sanwaPostStop;

    const uint8_t stage = (state == AppState::Boot)
                              ? bootStage(bootElapsedMs) : 0;
    // Only send boot frames when their image changes, not every 100 ms.
    // In particular, never resend a partial/no-roots frame at the end.
    if (state == AppState::Boot && stage == lastBootStage_) return false;
    if (state != AppState::Boot &&
        (nowMs - lastRenderMs_) < AppConfig::kRenderPeriodMs) return false;
    lastRenderMs_ = nowMs;

    const bool revealingWordmark =
        state == AppState::Boot &&
        stage == SLEWFORM_ROOT_STEPS + 1 &&
        lastBootStage_ != stage;

    // The SSD1309 doesn't swap full frames atomically over I2C. Turn pixels
    // off only for the logo-to-wordmark page transition, send the entire new
    // image while hidden, then turn pixels back on. No half-erased roots.
    if (revealingWordmark) display_.setPowerSave(1);
    display_.clearBuffer();
    switch (state) {
      case AppState::Boot: drawSplash(stage); break;
      case AppState::Standby:
        if (coolingSecondsLeft > 0)
          drawCooling(sensor, coolingSecondsLeft, fanDutyPercent, false);
        else if (bootElapsedMs >= AppConfig::kBootSplashMs &&
            (bootElapsedMs - AppConfig::kBootSplashMs) <
                FirmwareBuild::kSplashExtraMs)
          drawFirmwareSplash();
        else if (apName && apPassword)
          drawWifiSetup(apName, apPassword);
        else
          drawStandby(sensor, settings.cycle, stationIp, heaterLocked);
        break;
      case AppState::Setup: drawSetup(setupField, settings.cycle); break;
      case AppState::Settings: drawSettings(settingsField, settings); break;
      case AppState::Drying:
        technicalPage ? drawSystem(settings, sensor, ntc, fanDutyPercent,
                                   heaterLocked, heaterOn, pulsePhase, waitReason)
                      : drawDrying(settings.cycle, sensor, remainingSeconds,
                                  fanDutyPercent, heaterLocked, heaterOn,
                                  pulsePhase, waitReason);
        break;
      case AppState::Complete:
        if (coolingSecondsLeft > 0)
          drawCooling(sensor, coolingSecondsLeft, fanDutyPercent, true);
        else
          drawComplete(sensor, csvReady, csvSaveFailed);
        break;
      case AppState::Fault:
        drawFault(ntc.fault, pulseFault, coolingSecondsLeft,
                  csvReady, csvSaveFailed);
        break;
    }
    display_.sendBuffer();
    if (state == AppState::Boot) lastBootStage_ = stage;
    if (revealingWordmark) display_.setPowerSave(0);
    return revealingWordmark;
  }

 private:
  U8G2 &display_;
  bool awake_ = true;
  uint32_t lastInteractionMs_ = 0;
  uint32_t lastRenderMs_ = 0;
  uint8_t lastBootStage_ = 0;

  static uint8_t bootStage(uint32_t bootElapsedMs) {
    // 0 = upper emblem only; 1..11 = progressively longer roots;
    // 12 = separate wordmark screen.
    if (bootElapsedMs >= AppConfig::kBootWordmarkStartMs)
      return SLEWFORM_ROOT_STEPS + 1;
    if (bootElapsedMs < AppConfig::kBootRootHoldMs) return 0;
    const uint32_t step =
        (bootElapsedMs - AppConfig::kBootRootHoldMs) / SLEWFORM_ROOT_STEP_MS;
    return 1 + static_cast<uint8_t>(
        min(static_cast<uint32_t>(SLEWFORM_ROOT_STEPS - 1), step));
  }

  static const char *volumeName(BuzzerVolume volume) {
    switch (volume) {
      case BuzzerVolume::Off: return "OFF";
      case BuzzerVolume::Low: return "LOW";
      case BuzzerVolume::Medium: return "MED";
      case BuzzerVolume::High: return "HIGH";
    }
    return "LOW";
  }

  void drawSplash(uint8_t stage) {
    // Separate full-screen page; never display the wordmark below the emblem.
    if (stage == SLEWFORM_ROOT_STEPS + 1) {
      display_.drawXBMP(SLEWFORM_WORDMARK_X, SLEWFORM_WORDMARK_Y,
                        SLEWFORM_WORDMARK_WIDTH, SLEWFORM_WORDMARK_HEIGHT,
                        slewform_wordmark);
      return;
    }

    // Upper symbol stays fixed. Stage 0 is an intentional roots-free hold.
    display_.drawXBMP(SLEWFORM_SYMBOL_X, SLEWFORM_SYMBOL_Y,
                      SLEWFORM_SYMBOL_WIDTH, SLEWFORM_SYMBOL_HEIGHT,
                      slewform_symbol_upper);
    if (stage == 0) return;
    const uint16_t radiusSq4 = slewform_root_radius_sq_x4[stage - 1];
    const uint8_t stride = (SLEWFORM_SYMBOL_WIDTH + 7) / 8;
    for (uint8_t y = 0; y < SLEWFORM_SYMBOL_HEIGHT; ++y) {
      for (uint8_t x = 0; x < SLEWFORM_SYMBOL_WIDTH; ++x) {
        const uint16_t idx = y * stride + x / 8;
        const uint8_t packed = pgm_read_byte(&slewform_symbol_roots[idx]);
        if (!(packed & (1u << (x & 7)))) continue;
        const int16_t dx2 = 2 * x - SLEWFORM_ROOT_ORIGIN_X2;
        const int16_t dy2 = 2 * y - SLEWFORM_ROOT_ORIGIN_Y2;
        if (dx2 * dx2 + dy2 * dy2 <= radiusSq4) {
          display_.drawPixel(SLEWFORM_SYMBOL_X + x, SLEWFORM_SYMBOL_Y + y);
        }
      }
    }
  }

  // Pixel layout: reserve separate bands for values, metadata and actions.
  // Actual font raster and bounds are verified by tools/oled_preview.
  enum class Align : uint8_t { Left, Center, Right };
  void text(int x, int y, int width, const char *value,
            const uint8_t *font = u8g2_font_7x13_tf,
            Align align = Align::Left,
            const uint8_t *fallback = u8g2_font_6x10_tf) {
    display_.setFont(font);
    int w = display_.getUTF8Width(value);
    if (w > width && font != fallback) {
      display_.setFont(fallback);
      w = display_.getUTF8Width(value);
    }
    if (w > width) return;
    int offset = align == Align::Right ? width - w :
                 align == Align::Center ? (width - w) / 2 : 0;
    display_.drawUTF8(x + offset, y, value);
  }

  void title(const char *label, const char *right = "") {
    text(3, 11, right[0] ? 88 : 122, label, u8g2_font_helvB10_tf);
    if (right[0]) text(94, 11, 31, right, u8g2_font_7x13_tf, Align::Right);
  }

  void wifiIcon(int x, int y) {
    // Connection present, not measured signal strength.
    display_.drawLine(x, y+3, x+4, y);
    display_.drawLine(x+4, y, x+8, y);
    display_.drawLine(x+8, y, x+12, y+3);
    display_.drawLine(x+3, y+6, x+6, y+3);
    display_.drawLine(x+6, y+3, x+9, y+6);
    display_.drawPixel(x+6, y+9);
  }

  static void hhmm(char *buf, size_t size, uint32_t seconds, bool roundUp) {
    const uint32_t m = (seconds + (roundUp ? 59UL : 0UL)) / 60UL;
    snprintf(buf, size, "%02lu:%02lu", static_cast<unsigned long>(m / 60UL),
             static_cast<unsigned long>(m % 60UL));
  }

  void measures(const SensorSnapshot &sensor, int baseline = 35, bool labels = false) {
    char air[18] = "--.-", rh[18] = "--.-";
    if (sensor.valid && std::isfinite(sensor.temperatureC))
      snprintf(air, sizeof(air), "%.1f", sensor.temperatureC);
    if (sensor.valid && std::isfinite(sensor.humidityRh))
      snprintf(rh, sizeof(rh), "%.1f", sensor.humidityRh);
    if (labels) {
      // Two equal 50px columns, separated by 12px. Units belong to the headings.
      text(8, 13, 50, "Aria °C", u8g2_font_helvR08_tf, Align::Center);
      text(70, 13, 50, "Umid. %", u8g2_font_helvR08_tf, Align::Center);
      const bool wide = (air[0] && air[1] && air[2] && air[3] && air[4]) ||
                        (rh[0] && rh[1] && rh[2] && rh[3] && rh[4]);
      const uint8_t *digits = wide ? u8g2_font_helvB14_tf : u8g2_font_helvB18_tf;
      text(8, baseline, 50, air, digits, Align::Center, digits);
      text(70, baseline, 50, rh, digits, Align::Center, digits);
    } else {
      char a[24], h[24];
      snprintf(a, sizeof(a), "%s°C", air);
      snprintf(h, sizeof(h), "%s%%", rh);
      text(8, baseline, 50, a, u8g2_font_helvR08_tf, Align::Center, u8g2_font_6x10_tf);
      text(70, baseline, 50, h, u8g2_font_helvR08_tf, Align::Center, u8g2_font_6x10_tf);
    }
  }

  void drawFirmwareSplash() {
    title("SLEWFORM", "FW");
    text(2, 33, 124, FirmwareBuild::kId, u8g2_font_7x13_tf, Align::Center);
    text(2, 54, 124, FirmwareBuild::kMode, u8g2_font_7x13_tf, Align::Center);
  }

  void drawWifiSetup(const char *ssid, const char *password) {
    text(4, 13, 120, "Configura Wi-Fi", u8g2_font_helvB10_tf);
    text(4, 27, 120, ssid, u8g2_font_7x13_tf);
    char key[40];
    snprintf(key, sizeof(key), "PW: %s", password);
    text(4, 42, 120, key, u8g2_font_7x13_tf);
    text(4, 56, 120, "192.168.4.1", u8g2_font_7x13_tf);
  }

  void drawStandby(const SensorSnapshot &sensor, const CycleSettings &cycle,
                   const char *stationIp, bool heaterLocked) {
    (void)stationIp;
    measures(sensor, 35, true);
    char summary[32], time[12];
    hhmm(time, sizeof(time), static_cast<uint32_t>(cycle.durationMinutes)*60UL, false);
    snprintf(summary, sizeof(summary), "%s  %d°C  %s",
             cycle.material==MaterialProfile::Manual ? "Man." : MaterialPresets::label(cycle.material),
             cycle.targetTempC, time);
    text(8, 56, 112, heaterLocked ? "Imposta limiti" :
         !sensor.valid ? "Sensore in attesa" : summary,
         u8g2_font_helvR08_tf, Align::Center, u8g2_font_6x10_tf);
  }

  void drawSetup(SetupField selected, const CycleSettings &settings) {
    const char *label = "Materiale";
    const char *page = "1/3";
    char value[24]{};
    if (selected == SetupField::Profile) {
      snprintf(value, sizeof(value), "%s", MaterialPresets::label(settings.material));
    } else if (selected == SetupField::Temperature) {
      label = "Temperatura"; page = "2/3";
      snprintf(value, sizeof(value), "%d °C", settings.targetTempC);
    } else {
      label = "Durata"; page = "3/3";
      hhmm(value, sizeof(value), static_cast<uint32_t>(settings.durationMinutes)*60UL, false);
    }
    text(8, 13, 82, label, u8g2_font_helvR08_tf);
    text(99, 13, 21, page, u8g2_font_helvR08_tf, Align::Right);
    text(8, 38, 112, value, u8g2_font_helvB18_tf, Align::Center, u8g2_font_helvB14_tf);
    text(8, 56, 62, "M: avanti", u8g2_font_helvR08_tf);
    text(93, 56, 27, "- / +", u8g2_font_helvR08_tf, Align::Right);
  }

  void drawSettings(SettingsField selected, const PersistentSettings &settings) {
    char page[12];
    snprintf(page, sizeof(page), "%u/6", static_cast<unsigned>(selected)+1U);
    const char *label = "";
    char value[24]{};
    int16_t c = 0;
    switch (selected) {
      case SettingsField::BuzzerVolume:
        label="Volume buzzer";
        snprintf(value,sizeof(value),"%s",volumeName(settings.buzzerVolume)); break;
      case SettingsField::KeyClick:
        label="Suono tasti";
        snprintf(value,sizeof(value),"%s",settings.keyClick?"ON":"OFF"); break;
      case SettingsField::NtcPause: label="NTC pausa"; c=settings.thermal.ntcPauseC; break;
      case SettingsField::NtcRearm: label="NTC riavvio"; c=settings.thermal.ntcRearmC; break;
      case SettingsField::NtcFault: label="NTC max"; c=settings.thermal.ntcFaultC; break;
      case SettingsField::AirFault: label="Aria max"; c=settings.thermal.airFaultC; break;
    }
    bool thermal=static_cast<uint8_t>(selected)>=static_cast<uint8_t>(SettingsField::NtcPause);
    if (thermal) {
      if (c) snprintf(value,sizeof(value),"%d °C",c);
      else snprintf(value,sizeof(value),"Non impostato");
    }
    text(8, 13, 82, label, u8g2_font_helvR08_tf);
    text(99, 13, 21, page, u8g2_font_helvR08_tf, Align::Right);
    text(8, 38, 112, value, (thermal && !c) ? u8g2_font_helvB12_tf : u8g2_font_helvB18_tf, Align::Center);
    text(8, 56, 112, "M lungo: salva", u8g2_font_helvR08_tf, Align::Center);
  }

  static const char *heatStatus(bool locked, bool on, uint8_t phase,
                               uint8_t waitReason) {
    if (locked) return "Bloccato";
    if (on) return "Riscalda";
    if (phase == 1) return "Avvio fan";
    if (waitReason == 2) return "Pausa NTC";
    if (waitReason == 3) return "Pausa AIR";
    return "Calore off";
  }

  void drawDrying(const CycleSettings &settings, const SensorSnapshot &sensor,
                   uint32_t remainingSeconds, uint8_t fanDutyPercent,
                   bool heaterLocked, bool heaterOn, uint8_t pulsePhase,
                   uint8_t waitReason) {
    (void)settings; (void)fanDutyPercent;
    (void)heaterOn; (void)pulsePhase; (void)waitReason;
    measures(sensor, 13);
    char time[12];
    hhmm(time, sizeof(time), remainingSeconds, true);
    text(8, 26, 112, heaterLocked ? "Riscald. bloccato" : "Tempo residuo",
         u8g2_font_helvR08_tf, Align::Center);
    text(8, 57, 112, time, u8g2_font_helvB24_tf,
         Align::Center, u8g2_font_helvB24_tf);
  }

  void drawSystem(const PersistentSettings &settings, const SensorSnapshot &sensor,
                  const NtcSnapshot &ntc, uint8_t fanDutyPercent,
                  bool heaterLocked, bool heaterOn, uint8_t pulsePhase,
                  uint8_t waitReason) {
    char line[32];
    if (ntc.valid && std::isfinite(ntc.temperatureC))
      snprintf(line, sizeof(line), "NTC %.1f°C %.1fk", ntc.temperatureC,
               ntc.resistanceOhms/1000.0f);
    else snprintf(line, sizeof(line), "NTC non valida");
    text(4, 13, 120, line);
    snprintf(line, sizeof(line), "NTC %d/%d/%d°C", settings.thermal.ntcRearmC,
             settings.thermal.ntcPauseC, settings.thermal.ntcFaultC);
    text(4, 27, 120, line);
    snprintf(line, sizeof(line), "Set%d° Max%d°", settings.cycle.targetTempC, settings.thermal.airFaultC);
    text(4, 42, 120, line);
    snprintf(line, sizeof(line), "Fan %u%%", fanDutyPercent);
    text(4, 56, 55, line, u8g2_font_6x10_tf);
    text(61, 56, 63, heatStatus(heaterLocked,heaterOn,pulsePhase,waitReason),
         u8g2_font_6x10_tf, Align::Right);
    (void)sensor;
  }

  void drawCooling(const SensorSnapshot &sensor, uint32_t seconds,
                   uint8_t fanDutyPercent, bool completed) {
    text(8, 13, 112, completed ? "Raffreddamento" : "Raffr. dopo STOP",
         u8g2_font_helvR08_tf, Align::Center);
    char line[32];
    snprintf(line, sizeof(line), "%02lu:%02lu",
             static_cast<unsigned long>(seconds/60UL),
             static_cast<unsigned long>(seconds%60UL));
    text(8, 38, 112, line, u8g2_font_helvB18_tf, Align::Center, u8g2_font_helvB18_tf);
    if (sensor.valid && std::isfinite(sensor.temperatureC))
      snprintf(line, sizeof(line), "%.1f°C    Fan %u%%", sensor.temperatureC, fanDutyPercent);
    else snprintf(line, sizeof(line), "Fan %u%%", fanDutyPercent);
    text(8, 56, 112, line, u8g2_font_helvR08_tf, Align::Center);
  }

  void drawComplete(const SensorSnapshot &sensor, bool csvReady, bool csvSaveFailed) {
    text(8, 15, 112, "Ciclo terminato", u8g2_font_helvB12_tf, Align::Center);
    measures(sensor, 36);
    text(8, 56, 112, csvSaveFailed ? "Errore CSV" :
         (csvReady ? "CSV OK  -  ON/OFF" : "Salvataggio CSV"),
         u8g2_font_helvR08_tf, Align::Center);
  }

  static const char *faultText(NtcFault ntcFault, uint8_t code) {
    if (ntcFault == NtcFault::OpenCircuit) return "NTC circuito aperto";
    if (ntcFault == NtcFault::ShortCircuit) return "NTC cortocircuito";
    if (AppConfig::kHeaterStep09TrialMode) {
      // Active controller uses HeaterProductAir::Fault, NOT old raw-ohm codes.
      switch (static_cast<HeaterProductAir::Fault>(code)) {
        case HeaterProductAir::Fault::Unqualified: return "Limiti non validi";
        case HeaterProductAir::Fault::NtcInvalid: return "NTC non valida";
        case HeaterProductAir::Fault::NtcStale: return "NTC dato scaduto";
        case HeaterProductAir::Fault::AirInvalid: return "SHT45 non valido";
        case HeaterProductAir::Fault::AirStale: return "SHT45 dato scaduto";
        case HeaterProductAir::Fault::HeaterTooHot: return "NTC troppo calda";
        case HeaterProductAir::Fault::AirTooHot: return "Aria troppo calda";
        // Current SafetyController also maps the watchdog to code 8.
        case HeaterProductAir::Fault::FanLost: return "Ventola / watchdog";
        case HeaterProductAir::Fault::None: break;
      }
    } else if (AppConfig::kHeaterCommissioningMode) {
      switch (static_cast<HeaterCommissioning::Fault>(code)) {
        case HeaterCommissioning::Fault::NtcInvalid: return "NTC non valida";
        case HeaterCommissioning::Fault::NtcStale: return "NTC dato scaduto";
        case HeaterCommissioning::Fault::AirInvalid: return "SHT45 non valido";
        case HeaterCommissioning::Fault::AirStale: return "SHT45 dato scaduto";
        case HeaterCommissioning::Fault::AirLimit: return "Aria troppo calda";
        case HeaterCommissioning::Fault::NtcResistanceLimit: return "LIMITE NTC";
        case HeaterCommissioning::Fault::FanUnavailable: return "VENTOLA NON AVVIATA";
        case HeaterCommissioning::Fault::FanLost: return "VENTOLA / COMANDO";
        case HeaterCommissioning::Fault::OverallTimeout: return "TIMEOUT";
        case HeaterCommissioning::Fault::PulseWatchdog: return "WATCHDOG";
        case HeaterCommissioning::Fault::ManualStop: return "STOP MANUALE";
        case HeaterCommissioning::Fault::None: break;
      }
    }
    return ntcFault == NtcFault::InvalidReading ? "NTC non valida" : "Protezione attiva";
  }

  void drawFault(NtcFault ntcFault, uint8_t pulseFault,
                 uint32_t coolingSecondsLeft, bool csvReady, bool csvSaveFailed) {
    display_.drawRBox(4, 3, 120, 14, 2);
    display_.setDrawColor(0);
    text(5, 14, 118, "ALLARME - RISC. OFF", u8g2_font_helvB10_tf, Align::Center);
    display_.setDrawColor(1);
    text(4, 30, 120, faultText(ntcFault, pulseFault), u8g2_font_7x13B_tf, Align::Center);
    char line[32];
    if (coolingSecondsLeft > 0)
      snprintf(line, sizeof(line), "RAFFR. %02lu:%02lu",
               static_cast<unsigned long>(coolingSecondsLeft/60UL),
               static_cast<unsigned long>(coolingSecondsLeft%60UL));
    else snprintf(line, sizeof(line), "%s", csvSaveFailed ? "ERRORE CSV" :
                  csvReady ? "CSV SALVATO" : "HEATER OFF");
    text(4, 43, 120, line, u8g2_font_7x13_tf, Align::Center);
    text(4, 57, 120, "M: silenzia", u8g2_font_7x13_tf, Align::Center);
  }
};
