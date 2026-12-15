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

  void clockIcon(int x, int y) {
    display_.drawCircle(x+4,y+4,4);
    display_.drawVLine(x+4,y+1,4);
    display_.drawHLine(x+4,y+4,3);
  }

  static void hhmm(char *buf, size_t size, uint32_t seconds, bool roundUp) {
    const uint32_t m = (seconds + (roundUp ? 59UL : 0UL)) / 60UL;
    snprintf(buf, size, "%02lu:%02lu", static_cast<unsigned long>(m / 60UL),
             static_cast<unsigned long>(m % 60UL));
  }

  void measures(const SensorSnapshot &sensor) {
    char air[18] = "--.-", rh[18] = "--.-";
    if (sensor.valid && std::isfinite(sensor.temperatureC))
      snprintf(air, sizeof(air), "%.1f", sensor.temperatureC);
    if (sensor.valid && std::isfinite(sensor.humidityRh))
      snprintf(rh, sizeof(rh), "%.1f", sensor.humidityRh);
    text(2, 10, 59, "ARIA °C", u8g2_font_7x13_tf, Align::Center);
    text(67, 10, 59, "UMID. %", u8g2_font_7x13_tf, Align::Center);
    text(2, 35, 59, air, u8g2_font_logisoso22_tn, Align::Center, u8g2_font_logisoso18_tn);
    text(67, 35, 59, rh, u8g2_font_logisoso22_tn, Align::Center, u8g2_font_logisoso18_tn);
  }

  void drawFirmwareSplash() {
    title("SLEWFORM", "FW");
    text(2, 33, 124, FirmwareBuild::kId, u8g2_font_7x13_tf, Align::Center);
    text(2, 54, 124, FirmwareBuild::kMode, u8g2_font_7x13_tf, Align::Center);
  }

  void drawWifiSetup(const char *ssid, const char *password) {
    title("Configura Wi-Fi");
    text(3, 26, 122, ssid, u8g2_font_7x13_tf);
    text(3, 40, 122, "Password", u8g2_font_7x13_tf);
    text(3, 53, 122, password, u8g2_font_7x13B_tf);
    text(3, 63, 122, "192.168.4.1", u8g2_font_6x10_tf);
  }

  void drawStandby(const SensorSnapshot &sensor, const CycleSettings &cycle,
                   const char *stationIp, bool heaterLocked) {
    measures(sensor);
    display_.drawHLine(3, 39, 122);
    char profile[24], time[12];
    snprintf(profile, sizeof(profile), "%s %d°C",
             cycle.material==MaterialProfile::Manual ? "Manuale" : MaterialPresets::label(cycle.material),
             cycle.targetTempC);
    hhmm(time, sizeof(time), static_cast<uint32_t>(cycle.durationMinutes)*60UL, false);
    if (heaterLocked) {
      text(3, 50, 104, "Imposta limiti", u8g2_font_7x13_tf);
    } else {
      text(3, 50, 104, sensor.valid ? "Pronto" : "Sensore in attesa", u8g2_font_7x13_tf);
    }
    if (stationIp && stationIp[0]) wifiIcon(112,41);
    text(3, 62, 86, profile, u8g2_font_7x13B_tf);
    text(90, 62, 35, time, u8g2_font_7x13B_tf, Align::Right);
  }

  // Selection uses a compact pointer and inverse value only: the label
  // remains white on black, avoiding three dense rows of white background.
  void selectRow(int y, const char *label, const char *value, bool selected) {
    if (selected) {
      display_.drawLine(2, y-7, 5, y-4);
      display_.drawLine(5, y-4, 2, y-1);
      display_.drawRBox(68, y-11, 58, 14, 2);
    }
    text(9, y, 56, label, u8g2_font_7x13_tf);
    if (selected) display_.setDrawColor(0);
    text(71, y, 52, value, u8g2_font_7x13B_tf, Align::Right);
    display_.setDrawColor(1);
  }

  void drawSetup(SetupField selected, const CycleSettings &settings) {
    title("Imposta ciclo");
    char temp[16], time[12];
    snprintf(temp, sizeof(temp), "%d °C", settings.targetTempC);
    hhmm(time, sizeof(time), static_cast<uint32_t>(settings.durationMinutes)*60UL, false);
    selectRow(27, "Profilo", MaterialPresets::label(settings.material),
              selected == SetupField::Profile);
    selectRow(44, "Temp.", temp, selected == SetupField::Temperature);
    selectRow(61, "Durata", time, selected == SetupField::Duration);
  }

  void drawSettings(SettingsField selected, const PersistentSettings &settings) {
    char page[12];
    snprintf(page, sizeof(page), "%u/6", static_cast<unsigned>(selected)+1U);
    title("Impostazioni", page);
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
      case SettingsField::NtcFault: label="NTC allarme max"; c=settings.thermal.ntcFaultC; break;
      case SettingsField::AirFault: label="Aria allarme max"; c=settings.thermal.airFaultC; break;
    }
    bool thermal=static_cast<uint8_t>(selected)>=static_cast<uint8_t>(SettingsField::NtcPause);
    if (thermal) {
      if (c) snprintf(value,sizeof(value),"%d °C",c);
      else snprintf(value,sizeof(value),"Non impostato");
    }
    text(3, 25, 122, label, u8g2_font_7x13_tf, Align::Center);
    text(3, 48, 122, value, (thermal && !c) ? u8g2_font_helvB12_tf : u8g2_font_helvB18_tf, Align::Center);
    text(3, 62, 122, "M lungo: salva", u8g2_font_7x13_tf, Align::Center);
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
    (void)fanDutyPercent;
    measures(sensor);
    char profile[24], time[12];
    const char *name = settings.material==MaterialProfile::Manual
        ? "MAN" : MaterialPresets::label(settings.material);
    snprintf(profile, sizeof(profile), "%s %d°C", name, settings.targetTempC);
    const uint32_t total = static_cast<uint32_t>(settings.durationMinutes)*60UL;
    const uint32_t elapsed = total > remainingSeconds ? total - remainingSeconds : 0;
    const uint8_t filled = total ? static_cast<uint8_t>(120UL*elapsed/total) : 0;
    // The full-width progress band also separates live measures from metadata.
    display_.drawFrame(3, 39, 122, 4);
    if (filled) display_.drawBox(4, 40, filled, 2);
    text(3, 52, 65, profile, u8g2_font_7x13B_tf);
    text(3, 62, 65, heatStatus(heaterLocked, heaterOn, pulsePhase, waitReason),
         u8g2_font_7x13_tf);
    hhmm(time, sizeof(time), remainingSeconds, true);
    clockIcon(68,53);
    text(79, 62, 46, time, u8g2_font_logisoso18_tn, Align::Right, u8g2_font_logisoso16_tn);
  }

  void drawSystem(const PersistentSettings &settings, const SensorSnapshot &sensor,
                  const NtcSnapshot &ntc, uint8_t fanDutyPercent,
                  bool heaterLocked, bool heaterOn, uint8_t pulsePhase,
                  uint8_t waitReason) {
    title("Diagnostica");
    char line[32];
    if (ntc.valid && std::isfinite(ntc.temperatureC))
      snprintf(line, sizeof(line), "NTC %.1f°C %.1fk", ntc.temperatureC,
               ntc.resistanceOhms/1000.0f);
    else snprintf(line, sizeof(line), "NTC non valida");
    text(3, 25, 122, line);
    snprintf(line, sizeof(line), "NTC %d/%d/%d°C", settings.thermal.ntcRearmC,
             settings.thermal.ntcPauseC, settings.thermal.ntcFaultC);
    text(3, 37, 122, line);
    snprintf(line, sizeof(line), "Aria max %d°C", settings.thermal.airFaultC);
    text(3, 49, 122, line);
    snprintf(line, sizeof(line), "Fan %u%%", fanDutyPercent);
    text(3, 62, 58, line, u8g2_font_6x10_tf);
    text(62, 62, 63, heatStatus(heaterLocked,heaterOn,pulsePhase,waitReason),
         u8g2_font_6x10_tf, Align::Right);
    (void)sensor;
  }

  void drawCooling(const SensorSnapshot &sensor, uint32_t seconds,
                   uint8_t fanDutyPercent, bool completed) {
    title("Raffreddamento");
    char line[32];
    snprintf(line, sizeof(line), "%02lu:%02lu",
             static_cast<unsigned long>(seconds/60UL),
             static_cast<unsigned long>(seconds%60UL));
    text(3, 38, 122, line, u8g2_font_logisoso24_tn, Align::Center);
    if (sensor.valid && std::isfinite(sensor.temperatureC))
      snprintf(line, sizeof(line), "%.1f°C  Fan %u%%", sensor.temperatureC, fanDutyPercent);
    else snprintf(line, sizeof(line), "Fan %u%%", fanDutyPercent);
    text(3, 50, 122, line, u8g2_font_7x13_tf, Align::Center);
    text(3, 63, 122, completed ? "Ciclo terminato" : "Ciclo interrotto",
         u8g2_font_7x13_tf, Align::Center);
  }

  void drawComplete(const SensorSnapshot &sensor, bool csvReady, bool csvSaveFailed) {
    display_.drawCircle(64, 10, 8);
    display_.drawLine(60, 10, 63, 13);
    display_.drawLine(63, 13, 69, 6);
    text(3, 31, 122, "Ciclo terminato", u8g2_font_helvB12_tf, Align::Center);
    char line[32] = "--.- °C   --.- %";
    if (sensor.valid)
      snprintf(line,sizeof(line),"%.1f °C   %.1f %%",sensor.temperatureC,sensor.humidityRh);
    text(3, 44, 122, line, u8g2_font_7x13_tf, Align::Center);
    text(3, 61, 122, csvSaveFailed ? "Errore CSV" :
         (csvReady ? "CSV OK - ON/OFF" : "Salvataggio CSV"),
         u8g2_font_7x13_tf, Align::Center);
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
    display_.drawRBox(2, 1, 124, 15, 2);
    display_.setDrawColor(0);
    text(3, 12, 122, "ALLARME - RISC. OFF", u8g2_font_helvB10_tf, Align::Center);
    display_.setDrawColor(1);
    text(3, 29, 122, faultText(ntcFault, pulseFault), u8g2_font_7x13B_tf, Align::Center);
    char line[32];
    if (coolingSecondsLeft > 0)
      snprintf(line, sizeof(line), "RAFFR. %02lu:%02lu",
               static_cast<unsigned long>(coolingSecondsLeft/60UL),
               static_cast<unsigned long>(coolingSecondsLeft%60UL));
    else snprintf(line, sizeof(line), "%s", csvSaveFailed ? "ERRORE CSV" :
                  csvReady ? "CSV SALVATO" : "HEATER OFF");
    text(3, 45, 122, line, u8g2_font_7x13_tf, Align::Center);
    text(3, 62, 122, "M: silenzia", u8g2_font_7x13_tf, Align::Center);
  }
};
