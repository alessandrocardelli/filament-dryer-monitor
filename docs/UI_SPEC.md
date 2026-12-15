# Front-panel UI specification

Status: **V1 interaction model accepted 2026-10-08**.  
Historical V1 interaction model shared with `main`; the experimental branch has implemented later controls/services. See [PROJECT_STATE](PROJECT_STATE.md) for software/operator/physical distinctions. Final autonomous thermal qualification remains pending.

This document defines the intended user interaction for the 1.54-inch SSD1309 128×64 OLED, the four front-panel buttons, the passive buzzer and the internal diagnostic LED. It does not define final heater-control gains, safety thresholds, temperature/time ranges or material-profile values; those remain gated by thermal/NTC validation.

## 1. Design goals

1. The dryer must be fully usable from the front panel without Wi-Fi, a phone or the web UI.
2. The normal workflow must remain simple enough to operate without nested menus.
3. Safety logic must remain independent of display/menu state.
4. Faults override normal UI presentation and cannot be cleared merely by silencing the buzzer.
5. The web UI is an additional interface for logging, history, diagnostics and advanced configuration; it is not required for ordinary drying cycles.
6. The front panel should expose the most useful live measurements at a glance: chamber temperature and relative humidity.

## 2. Hardware mapping

Current released hardware mapping:

| Front-panel function | Reference / signal | ESP32 GPIO |
|---|---|---:|
| ON/OFF button | SW3 / BTN_ONOFF | IO35 |
| M button | SW4 / BTN_M | IO32 |
| UP button | SW5 / BTN_UP | IO14 |
| DOWN button | SW6 / BTN_DOWN | IO27 |
| OLED | J4 / SSD1309, I²C address 0x3C | SDA IO21 / SCL IO22 |
| SHT45 | J3, I²C address 0x44 | SDA IO21 / SCL IO22 |
| Passive buzzer | BZ1 / BUZ_DRV | IO33 |
| Internal diagnostic LED | D3 / LED_DRV | IO26 |

All four front-panel buttons are active-low and have pull-ups. Short press, long press and UP/DOWN autorepeat are therefore firmware behaviors rather than hardware constraints.

Physical layout places ON/OFF and M on the left side of the display and UP/DOWN on the right.

## 3. Meaning of ON/OFF

ON/OFF is a **cycle-control button**, not a hardware power switch.

When the dryer has 24 V input power, the controller remains powered. In V1:

- after boot or reset, the controller enters safe `STANDBY`;
- heater and fan default OFF until application logic explicitly enables them;
- a drying cycle is never automatically resumed after power loss, reset or watchdog restart;
- restarting a previous cycle may be considered only as a future deliberate feature with appropriate safety handling.

## 4. Application state model

The V1 user-facing state machine is:

```text
BOOT
  |
  v
STANDBY <---- COMPLETE
  |
  v
SETUP
  |
  v
DRYING
  |
  +------> COMPLETE

BOOT / STANDBY / SETUP / DRYING / COMPLETE
                    |
                    +------> FAULT
```

`FAULT` has display and buzzer priority over all normal states. A future `COOLDOWN` state may be inserted between `DRYING` and `COMPLETE` if final fan-control policy requires it.

The UI state machine must not own heater safety. Control/safety logic independently decides whether heater and fan commands are permitted.

## 5. Button semantics

Default long-press threshold: approximately **1.5 s**, implemented as a firmware constant so it can be tuned after use testing.

### STANDBY

| Button | Short press | Long press |
|---|---|---|
| ON/OFF | Start the currently configured cycle | Same as short press or no extra action |
| M | Enter setup | Enter settings menu |
| UP | No direct action | No direct action |
| DOWN | No direct action | No direct action |

If the OLED is asleep, the first key press wakes the display and is consumed; it must not also start or modify a cycle.

### SETTINGS

From STANDBY, a long press on M opens SETTINGS. Initial persisted options:

- buzzer volume: OFF / LOW / MED / HIGH;
- key click: ON / OFF.

M short selects the next setting; UP/DOWN modify it; M long saves and returns to STANDBY. Settings are stored in ESP32 Preferences/NVS. Active-cycle state is never persisted for automatic restart.

### SETUP

V1 editable fields:

1. PROFILE;
2. target chamber temperature;
3. cycle duration.

Fan remains fixed by the selected experimental policy, rather than an editable field.

**Implemented experimental UI; persistence and START/STOP operator-reported, exact board image unconfirmed (see PROJECT_STATE):** SETUP has exactly three selections: PROFILE, TEMP, DURATION (fan remains fixed 100% for the current experimental heater). PROFILE cycles MANUALE / PLA / PLA+ / PVB using UP/DOWN. The preliminary brand-specific suggestions from Work are PLA45C/6h, PLA+50C/8h, PVB45C/8h; each choice only fills the existing temperature/time settings within the same 40–55C/15min–12h bounds. A manual change to TEMP/DURATION changes the profile label to MANUALE, preserving the new values. Selecting MANUALE directly retains prior values; switching to a named preset loads that preset's original suggestion. M short cycles PROFILE→TEMP→DURATION; M long saves and returns. ON/OFF short starts the displayed cycle subject to unchanged safety checks. `SettingsStore` uses optional NVS `mat` in existing schema1, avoiding reset of saved settings. This is **not a manufacturer-approved universal drying recipe or new heater limit**. RH still has no automatic stop function; no fan or heater-control change.

| Button | Short press | Long press |
|---|---|---|
| ON/OFF | Start cycle using displayed settings | No additional action |
| M | Select next editable field | Cancel/return to standby |
| UP | Increase selected value | Autorepeat increase |
| DOWN | Decrease selected value | Autorepeat decrease |

The selected value is visually highlighted/inverted.

### Contextual button hints — rejected trial

[D024](DECISIONS.md#d024--setup-back-action-contextual-button-label-trial-rejected) records that small context-sensitive labels at the four button edges were tried and rejected: they crowd/overlap primary content on128×64. Do not reserve persistent hint space in normal V1 screens. Preserve the rejection rationale in D024.

### DRYING

Cycle parameters are **locked in V1 once the cycle starts**. This avoids accidental setpoint/time changes during initial application development.

| Button | Short press | Long press |
|---|---|---|
| ON/OFF | No stop action | Stop cycle and return to standby after confirmation/hold completes |
| M | Cycle information pages | Entering setup/settings is not allowed |
| UP | Reserved / no action in V1 | Reserved |
| DOWN | Reserved / no action in V1 | Reserved |

A later firmware revision may permit controlled in-cycle edits, but that is not part of V1.

### COMPLETE

- Heater is OFF.
- Fan behavior after cycle completion is defined by the final control policy; if a cooldown is required, the display must show it explicitly.
- ON/OFF short press acknowledges completion and returns to `STANDBY`.
- M may cycle the final measurement/summary pages until completion is acknowledged.

### FAULT

- Fault presentation overrides the current page.
- Heater is inhibited according to the safety controller.
- M short press silences/acknowledges the audible alarm only.
- Silencing the buzzer does **not** clear the fault and does not re-enable the heater.
- ON/OFF long press may request fault reset only after the underlying fault condition has cleared and the safety logic permits reset.
- If the fault remains present, the system stays in `FAULT`.

## 6. OLED content

UI9.2 study: clean large numeric display, separate metadata/footer, full-width progress and fixed-width countdown; regular labels and inverse selected value, simplified status and alarm. All 60 native framebuffer fixtures passed layout audit, 721 minute strings fit. UI9.1 timer omission corrected. No state/button/control changes. Actual screenshots reviewed; operator acceptance pending. See [evidence](evidence/ui/UI9.2-preview/run-report.txt).

**Preview-first review:** all future OLED design changes must be rendered from actual Ui.h with the exact U8g2 library via `tools/oled_preview/run.sh`; review the native 128×64 pixel output and layout findings before asking the operator to flash. Compilation alone does not demonstrate visual quality. Host simulation excludes physical OLED contrast, optics and I2C timing. Verified 53 actual frames byte-identical to uninstrumented renderer; UI8.1 standby text intersects header rule. See [native preview evidence](evidence/ui/UI8.1-preview/run-report.txt).

UI8.1 typography: Operator feedback 15 Dec: UI8 fonts difficult to read on real OLED; precise installed revision and photos not supplied. UI8.1 replaces miniature/proportional text with fixed-pitch bold X11 6x13B labels and 9x18B numbers, shortens labels and redistributes rows. No changes to application loop, control, navigation, buzzer or data; display only. Visual readability remains to be confirmed on hardware.

**UI8 presentation update (15 Dec, operator approved implementation):** replaces the historical wireframes below with a coherent monochrome layout. STANDBY shows SLEWFORM, connection indicator, AIR/RH and selected profile/target/duration (or unconfigured limits message); SETUP three aligned rows with highlighted rounded selection; SETTINGS six existing fields with large centered values; DRYING displays profile, AIR/RH, setpoint, actual heat/wait status, timer-derived progress and remaining time. M retains the technical page with actual NVS NTC rearm/pause/hard and AIR hard values. Existing cooldown is presented as its own countdown page after timer expiry or STOP; menu/acknowledgement blocked while that pre-existing cooldown runs, preventing menu entry from stopping fan. COMPLETE is displayed after cooldown, with final CSV status. Fault display uses active HeaterProductAir codes; shared code8 is conservatively labelled fan/watchdog. No artificial safety limits or automatic humidity stop; all original button meanings, boot logo/chime and independent control remain. Obsolete Sanwa measurement beeps are silenced, its sampling clock retained for trace continuity. No physical screenshot yet.

The display is 128×64 monochrome. Layouts below are functional wireframes, not final pixel-perfect artwork.

### 6.1 BOOT

On power-up/reset, show the D023 root-growth sequence followed by the separate SLEWFORM wordmark. Active asset: `firmware/assets/slewform/slewform_animation_compact.h`; the combined static bitmap is legacy.

The splash is accompanied by a **short original two-step rising startup chime**, intentionally giving a classic handheld-console startup feel without reproducing the Game Boy sound note-for-note. The implemented sequence lasts **4.15s** after OLED initialization; D023 preserves timing revisions and the original short-splash feedback.

Safety-critical initialization and safe output defaults happen before/under the splash; the branding sequence must not delay putting heater/fan outputs into their safe state. OLED initialization should blank the display before the first visible frame to suppress random power-up RAM artifacts. Initialization should remain non-blocking where practical.

### 6.2 STANDBY home screen

Primary information is live chamber temperature and relative humidity:

```text
 FILAMENT DRYER

 22.4 C      63 %RH

 Ready
```

The exact typography may use larger digits and unit glyphs than shown in the ASCII mock-up.

After an inactivity timeout (initial target about 60 s), the OLED may blank/sleep to reduce unnecessary OLED aging. The first subsequent button press only wakes it.

### 6.3 SETUP screen

```text
 SET CYCLE

 PROFILE     MANUALE
 TEMP       [55 C]
 TIME        04:00
```

M moves the highlight. UP/DOWN modify the highlighted field.

Implemented UI bounds:40–55°C in1°C steps,15min–12h in15min steps (`AppConfig.h`). These are selectable software values, not physical qualification of the range.

### 6.4 DRYING main page

```text
 DRYING        02:37
 54.8 C      18.6 %RH

 SET 55 C     FAN 65%
 HEAT ON
```

Priorities:

1. current chamber temperature;
2. current relative humidity;
3. remaining time;
4. target temperature;
5. actuator/control status in compact form.

If space is tight, temperature/RH and remaining time take precedence over secondary status text.

### 6.5 Technical/system page

Accessible with M while drying or from standby:

```text
 SYSTEM / HEATER
 Air SHT45  54.8 C
 NTC R      12.34 kOhm
 H 63%       F 65%
```

The displayed values above are illustrative, not qualification measurements. SHT45 is the **chamber-air temperature**; NTC is the **electrical resistance of the thermistor embedded in the heater assembly**. Until a heater-local thermal model and limits have been validated, the technical page shows NTC resistance (kOhm) and faults, **not an unqualified NTC temperature in °C**. A future approved heater-temperature estimate, if introduced, must remain explicitly separate from SHT45 chamber air and must not be treated as a co-located measurement.

### 6.6 Diagnostics page

Example:

```text
 STATUS
 SHT45       OK
 NTC         OK
 LOG         ON
 WiFi        AP
```

Only show states the firmware can actually determine reliably. Do not invent an `OK` state for unvalidated functions.

### 6.7 COMPLETE

```text
    COMPLETE

    54.1 C
    17.8 %RH

 Cycle finished
```

Completion remains visible until acknowledged or until an agreed timeout is added later.

### 6.8 FAULT

Use plain-language fault identification as the primary message rather than only an error number.

Example:

```text
 !! FAULT !!

 HEATER NTC
 invalid / open

 HEATER OFF
 M = mute
```

Another example:

```text
 !! OVER TEMP !!

 Heater 92.4 C

 HEATER OFF
```

A compact error code may also be logged/displayed for service diagnostics, but it should not replace the readable description.

## 7. Relative humidity in V1

SHT45 RH is always useful for live monitoring, logging and judging drying trend.

For V1, **relative humidity is not by itself an automatic cycle-termination criterion**. Heating changes RH strongly through temperature, so a robust humidity-based completion algorithm must be designed and validated deliberately before it can stop a cycle.

V1 completion is therefore time/control based. Humidity-driven or trend-driven completion is a future feature.

UI7 dashboard adds read-only absolute humidity (g/m³) and dew point (°C) from SHT45 temperature/RH using the same Magnus approximation as the experimental analysis. Invalid data are displayed as unavailable; zero RH has zero AH and undefined dew point. Both web pages show the live values. The diagnostic page can plot AIR, RH, AH or dew point against elapsed CSV timestamps, using existing logged samples when history access is permitted. Raw CSV and OLED unchanged; derived values never participate in heater/fan/cycle control. UI7 live indicators and history selector presence accepted in STANDBY on 15 Dec; full graph rendering not shown. UI7.1 reuses the main page field/select styling for the diagnostic metric selector.

## 8. Fan behavior exposed to the UI

V1 exposes the fan as `AUTO` to the normal user.

The already measured first-article 25 kHz fan thresholds are 25% as the first tested start-from-rest duty and 15% as the lowest tested sustained-running duty. The historical main SAFE BRING-UP policy deliberately retains margin: 100% for 1 s at cycle start, then 40% for the remainder of the DRYING test cycle. This is a validation policy, not the final FAN AUTO algorithm. That historical policy stops the fan at stop/completion. The selected experimental policy commands100%,5s prerun and90s post-heat cooling; final qualified FAN AUTO behavior remains open.

Manual fan percentage can remain available only on a technical/service page if needed for development. It is not a normal V1 cycle-setting requirement.

## 9. Buzzer behavior

BZ1 is passive and can vary frequency and approximate loudness using PWM duty cycle. First-article tests confirmed a tone around 2.7 kHz and a three-note melody; 50% duty was subjectively too loud.

Recommended V1 event mapping:

| Event | Audible behavior |
|---|---|
| Power-up / reset | short original two-step rising Slewform startup chime |
| Button/key feedback | optional very short tick; user-configurable |
| Cycle start | one short confirmation beep |
| Cycle complete | three-note ascending melody, played once |
| Recoverable warning | two short beeps |
| Safety fault | distinctive repeating alarm until muted/acknowledged |
| Fault reset accepted | one short confirmation beep |

Software loudness setting: `OFF / LOW / MED / HIGH`, with final PWM duty values tuned empirically. These are approximate acoustic levels, not calibrated sound-pressure levels.

Normal running must not generate repetitive beeps.

## 10. Internal diagnostic LED D3

D3 is **not** a user-facing indicator because it is hidden inside the installed dryer. It follows D021 unchanged:

| Diagnostic state | D3 pattern |
|---|---|
| Early boot / initialization | solid ON until initialization completes |
| Normal application running | heartbeat: ~100 ms ON every 2 s |
| Recoverable peripheral/sensor warning | double pulse every 2 s |
| Safety/fault state inhibiting controlled outputs | 250 ms ON / 250 ms OFF repeating |
| Board unpowered / firmware halted before LED initialization / GPIO unavailable | OFF |

The LED is useful during development and service after opening the dryer. Safety behavior must never depend on D3.

## 11. Firmware architecture requirements

The application should separate at least these concerns:

- **input manager**: debounce, short/long press, autorepeat;
- **UI state/presentation**: page selection and rendering;
- **cycle controller**: timer and high-level drying state;
- **sensor layer**: SHT45 and NTC acquisition/conversion;
- **safety controller**: independent permission/inhibition for heater operation;
- **fan controller**;
- **buzzer/event manager**;
- **logging layer**;
- **web interface**.

No display page, menu operation or buzzer state may bypass the safety controller.

The normal main loop must remain cooperative/non-blocking. Button holds, melodies, screen timeouts and sensor conversions should be timestamp/state driven rather than implemented with long blocking delays.

## 12. Persistence

V1 should persist user configuration such as:

- last target temperature;
- last cycle duration;
- buzzer loudness;
- key-feedback preference;
- future Wi-Fi/UI preferences as required.

Do **not** persist an active-cycle state in a way that causes automatic heater restart after reboot.

## 13. Items intentionally still open

The following are not decided by this UI specification:

- physical qualification of the implemented target-temperature and duration ranges;
- final heater control algorithm and gains;
- NTC conversion/calibration and all safety thresholds;
- fan AUTO policy and post-cycle cooldown duration;
- physical drying validation of implemented advisory MANUALE/PLA/PLA+/PVB shortcuts;
- humidity/trend-based automatic completion;
- exact fonts, pixel coordinates and iconography;
- exact buzzer PWM duty values for LOW/MED/HIGH;
- further web UI requirements beyond the implemented and visually accepted dashboards;
- CSV identity/completeness metadata; existing logging/history is implemented.

These must be resolved from hardware/safety validation and later application requirements rather than guessed from the panel design.
