# Thermal experiment ledger

Index of original protocols, raw data, manual readings and derived analyses. Current state and one next activity are in [PROJECT_STATE](PROJECT_STATE.md) and [TODO](TODO.md). Historical reports retain their original conclusions and missing fields; later evidence can supersede them without editing the raw measurements.

## 26 November 2026 — J7 known-resistor ADC check (physical, non-heating)

**Purpose and relation to prior test:** the 22-Nov Noctua+ASA AIR55 trial stopped with the old OEM thermistor reporting 7,089.7 Ω. Earlier electrical ADC first-article calibration had only characterized ~33–100 kΩ. The pre-existing [J7 test protocol](../TODO.md) specified known ±1% resistors, an independent multimeter reading, three HTTP readings for each point and a **provisional** ±2% mean-error acceptance target, preferably ±1% near 6.8–10 kΩ. The result informs the forthcoming new Vishay NTC cold checkout, **not** a new hot-test authorization. The 4.7kΩ point was supplied subsequently within the same operator session and is consolidated here rather than making another chronological report.

**Source/image/assembly evidence:** protocol and code state at branch `experiment/step10-heater-diagnostics-air25-2026-10-28`, parent source/docs HEAD `22d56e1a5fdd08ae473512d735e9270b79517706` before results were committed. Operator last identified on-device firmware as `HOT-261031-N8580` on 22-Nov; no new upload reported, but the build ID was **not re-read** during these resistance measurements. UI5 HEATER-capable code is only CI-tested, **not flashed**. PCB netlist `hardware/Filament_Dryer_Monitor.net`: J7 pin1 GND, pin2 NTC to GPIO34/R28 47 kΩ pullup; protocol instructs a well-insulated JST-GH adapter and **J5 physically disconnected** while injecting substitution resistors, STANDBY and no START. **Actual J5 disconnected state, adapter used and screen mode were instructed but not explicitly reconfirmed by operator**; no heating, fan run or faults were reported. Independent resistance instrument: Sanwa multimeter (exact model, range, accuracy specifications and serial not reconfirmed); Sanwa heater contact **probe is removed** and unrelated to this DMM resistance reading. Operator supplied the DMM readings and three successive `ntc_ohms` HTTP readings per resistor from the ESP32 via `http://10.95.219.150/api/status` (port80); name `filament-dryer.local` failed to resolve in this session, raw IP succeeded.

**Original operator data, retained in the order received, all resistances in Ω** (the three ESP32 values below are verbatim readings, not synthetic test fixtures):

| Nominal resistor | Sanwa DMM | ESP32 #1 | ESP32 #2 | ESP32 #3 | ESP32 mean | Mean error vs DMM | Max–min span |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 100,000 | 99,900 | 100,154.4 | 100,853.5 | 100,017.1 | 100,341.7 | +0.442% | 836.4 |
| 47,000 | 46,800 | 47,433.7 | 47,444.2 | 47,170.0 | 47,349.3 | +1.174% | 274.2 |
| 22,000 | 21,930 | 22,018.8 | 21,928.9 | 22,092.1 | 22,013.3 | +0.380% | 163.2 |
| 10,000 | 9,970 | 10,111.6 | 10,096.2 | 10,105.2 | 10,104.3 | +1.347% | 15.4 |
| 8,200 | 8,170 | 8,256.6 | 8,262.6 | 8,225.4 | 8,248.2 | +0.957% | 37.2 |
| 6,800 | 6,770 | 6,919.1 | 6,922.5 | 6,883.7 | 6,908.4 | **+2.045%** | 38.8 |
| 4,700 | 4,690 | 4,849.3 | 4,851.4 | 4,806.1 | 4,835.6 | **+3.104%** | 45.3 |

**Derivation:** `mean = (R1+R2+R3)/3`; `error% = 100*(mean - Sanwa_DMM)/Sanwa_DMM`. All **7** mean biases are positive, range +0.380% to **+3.104%**. **5 of 7 points satisfy the provisional ±2% target; 6,770 Ω misses narrowly** (+2.045%, +138.4 Ω), and the added **4,690 Ω point clearly misses** (+3.104%, +145.6 Ω). The 9,970 Ω point exceeds the separate preferred ±1% goal (+1.347%). The additional 4.69kΩ point supports a **low-end increasing positive bias**, although errors across the complete 4.69–99.9kΩ range are not monotonic. This warrants electrical verification of the **voltage-divider/ADC low-end transfer** before claiming calibrated local temperature. It does **not** by itself identify ADC nonlinearity as the root cause: the existing calibration fit came from 33–100kΩ, and no direct under-power node voltage, DMM uncertainty or independent rail/pullup remeasurement was supplied. Preserve the current coefficients pending diagnostics; do not silently call the whole series PASS or repeat these seven points. The hot-test-critical 6.8–10kΩ region has now been measured against known resistors.

**Missing original fields and limitations:** chat text contains all **21** submitted ESP32 resistance readings and **seven** DMM readings above; no exported original HTTP JSON file, CSV, serial `adc/corr` mV, DMM node voltages, power supply/ambient temperature logs, sample timestamps beyond chronological order, fault/status fields, photos or numeric air measurements were supplied. No raw-data file hash exists to claim. Date is the chat's 2026-11-26 local session date (Europe/Stockholm UTC+01:00); exact sample times not recorded. No electrical correction, physical heater enable, new NTC installation, flash or safety threshold change was performed by the assistant.

**Assessment and next gate:** The series is now complete over **4.69–99.9kΩ**, including the originally optional low-end extension. A formal ±2%-all-points acceptance is **not achieved**: the added 4.69kΩ point has +3.104% mean bias, confirming materially reduced accuracy at the lowest tested voltage. The subsequent derived analysis below supports a provisional end-to-end correction; no independent physical validation has yet occurred. The single next assembly gate remains receipt/MPN verification and cold installation of Vishay `NTCS0603E3104FXT`, followed by ambient R/T plausibility with J5 disconnected; cold checks do not qualify high-temperature accuracy. Any later AIR55/Noctua run remains a separately reviewed, attended physical/safety gate without the removed Sanwa contact probe.

### Derived software correction — UI6 candidate, 26 November

Operator explicitly requested the correction after the seven-point series. Confirmed old device-source `1cd96dd76500dfb4d161e1b445d8df6c9d8e524b` and UI5 use identical electrical parameters: slope 0.984369, offset -2.322mV, effective 3311mV rail and 46572Ω pullup. With no directly sampled node mV, invert the existing divider equation: `legacyMv=3311*reportedOhms/(46572+reportedOhms)`. Compare that estimate to the same equation applied to DMM reference R, then fit a single residual voltage offset. This identifies an effective end-to-end correction, **not an independently isolated physical ADC error**. Equal-weight constant offset 6.004mV: maximum mean error 0.915%, leave-one-resistor-out max 1.067%. Relative-resistance-error weighted constant fit 6.7956mV (weights proportional to squared d ln R/dV at each reference): max mean 0.660%, leave-one-resistor-out max 0.991%; selected rounded 6.8mV. Affine fit (6.937mV intercept, -0.000957 slope) max mean 0.684%, leave-one-out max 0.947%; extra fitted parameter not justified by seven points. No high-order or piecewise fitted curve.

| DMM Ω | Original mean error | Corrected mean R Ω (replay) | Corrected mean error | Nominal Vishay equivalent T error |
| ---: | ---: | ---: | ---: | ---: |
| 99900 | +0.442% | 99396.0 | -0.505% | +0.113°C |
| 46800 | +1.174% | 46961.9 | +0.346% | -0.084°C |
| 21930 | +0.380% | 21806.5 | -0.563% | +0.154°C |
| 9970 | +1.347% | 9963.0 | -0.070% | +0.022°C |
| 8170 | +0.957% | 8116.0 | -0.661% | +0.211°C |
| 6770 | +2.045% | 6782.6 | +0.186% | -0.061°C |
| 4690 | +3.104% | 4719.3 | +0.625% | -0.214°C |

Max absolute mean resistance error 3.104% -> 0.661%; max individual sample 3.441% -> 0.961%; max nominal temperature equivalent error 1.048 -> 0.214°C. The source change in `firmware/NtcReadoutCalibration.h` subtracts 6.8mV only when converting resistance after the original 150/3000mV electrical fault checks; legacy diagnostic corr mV is retained. AppConfig electrical parameters, manufacturer Vishay table, SafetyController, four menu thresholds, GPIO19 heater capability, timing/fault protections and D034 numerical envelope are untouched. Numerical provenance: the 6.8mV correction is **MEASURED_CHARACTERIZATION-derived / PROVISIONAL_EXPERIMENT**, fitted on seven resistor observations, not a component rating or verified physical calibration. All thermal setpoints, timing, fan and TCO105 classifications remain exactly D034. Outside 4.69–99.9kΩ no new empirical accuracy claim. Independent confirmation is pending; host replay (including 21 input samples, monotonicity, invalid inputs) is not a physical PASS. Do not energize heater during resistor substitution.

**Focused confirmation protocol:** with power OFF, J5 physically disconnected, appropriate insulated J7 adapter, STANDBY and no START, load UI6 via Arduino IDE after confirming the correct branch/source and build identity. Use the already-measured 9.97kΩ and 4.69kΩ resistors (or remeasure with Sanwa if changed), three HTTP ntc_ohms readings ~2s apart at each point; record firmware splash, actual DMM references, observations, mean/error/spread and faults. Acceptance: mean within ±2%, preferably ±1%; if it misses, measure actual J7 node voltage and reassess before altering coefficients again. No full seven-point repetition, no Sanwa thermal probe. Remove resistors with power OFF, keep J5 disconnected. Confirm new Vishay MPN, solder/install, check ambient R/T with UI6, then separately review the existing thermal envelope before attended Noctua AIR55. No heating authorization from source/host test.

### UI6 focused physical confirmation — PASS at three points, 26 November

After UI6 source `a67fda5f2f42e9d3eb46923d9abe072f072e5caa` was committed, [Actions run 45878786080](https://github.com/alessandrocardelli/filament-dryer-monitor/actions/runs/45878786080), job 140112516933, completed SUCCESS: source checks, GPIO/fault mocks, 21-sample calibration replay and other host tests, exact Arduino ESP32 core 3.3.12/U8g2 2.36.19 compile and artifact archive. Operator then supplied the requested new six HTTP resistance readings in the UI6 retest context at approximately 21:51 UTC+01:00 (chat time, not individual sample times). The 4.69kΩ resistor remained installed during firmware change; the original 9.97kΩ resistor had been returned to its bag, so a different nominal 10kΩ resistor was selected and independently measured as 9.96kΩ. This substitution is valid and supplies a fresh reference, not a paired measurement on the same component. The exact on-device splash/build ID and binary hash, J5 disconnected state, adapter, STANDBY and sample times were not explicitly re-confirmed in the operator's message; UI6 identity is inferred from the immediate upload/retest context and the observed behavior. No heater run or faults were reported. Sanwa DMM model/specification and under-power node mV were not supplied.

| DMM Ω | ESP32 #1 Ω | ESP32 #2 Ω | ESP32 #3 Ω | Mean Ω | Mean error | Span Ω | Max absolute single error |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 4690 | 4680.5 | 4723.5 | 4730.9 | 4711.633 | +0.461% | 50.4 | 0.872% |
| 9960 | 9953.7 | 9957.5 | 9963.9 | 9958.367 | -0.016% | 10.2 | 0.063% |
| 99900 | 99978.3 | 100004.0 | 99841.4 | 99941.233 | +0.041% | 162.6 | 0.104% |

At the operator's request to check for degradation at higher resistance, the 99.9kΩ reference was subsequently retested in the same UI6 context; the three additional values are recorded above. The observed mean bias improved from +0.442% to +0.041% and the observed three-sample span fell from 836.4Ω to 162.6Ω. This does not establish a general noise reduction caused by the offset. The observed result is better than the numerical prediction of -0.505% at this reference; actual ADC samples vary between acquisitions. Exact new sample times and build ID were not separately supplied. **PASS within the explicitly limited physical three-point verification scope.** All three means and all nine individual values satisfy ±1% vs the reported Sanwa references, tighter than the provisional ±2% gate. 4.69kΩ mean bias improved from +3.104% to +0.461%; at nominal 10kΩ the previous +1.347% became -0.016% with a different reference resistor. Retain the UI6 6.8mV end-to-end correction unchanged. No further resistor series or firmware revision is warranted by these results. The seven-point numerical replay is not a new physical sweep; only the three post-correction points were observed; 47, 22, 8.2 and 6.8kΩ have not been retested on UI6. Absolute thermometer accuracy, DMM uncertainty, sensor tolerance/thermal contact, behavior at actual hot board temperature and TCO/material safety are not qualified. No new firmware modification or heating authorization. Next: with power OFF remove test resistor, keep J5 disconnected, verify delivered Vishay NTCS0603E3104FXT, install and perform cold R/T plausibility using UI6. 

### 28 November 2026 — installed Vishay cold plausibility, UI6 identity confirmed

Operator reports the new Vishay NTC installed. The original complete HTTP status pasted by the operator is preserved verbatim below (single snapshot; no independent packaging photo, DMM resistance of installed sensor, or mount inspection supplied). Source `a67fda5f2f42e9d3eb46923d9abe072f072e5caa`, CI #45878786080 PASS; subsequent HEAD `2ad5cad77f3dbea975b4ed1828fa10f55bdeac2a` is documentation only. This snapshot now explicitly identifies the installed UI6 build string. The planned cold gate instructed J5 physically disconnected; actual disconnect was not explicitly reconfirmed in this report. No heater command or active cycle in the snapshot.

```json
{"firmware":"HOT-261126-UI6","ms":528075,"air_c":17.02,"rh":67.24,"ntc_ohms":139782.7,"ntc_c":17.79,"ntc_model":"NTCS0603E3104FXT","ntc_pause_c":0,"ntc_rearm_c":0,"ntc_fault_c":0,"air_fault_c":0,"thermal_limits_valid":false,"session_ntc_min_ohms":null,"air_valid":true,"ntc_valid":true,"heater_command":false,"cycle":false,"fault":false,"fan_percent":0,"phase":0,"pulses":0,"pulse_goal":0,"pulse_fault":0,"wait_reason":0,"cumulative_heat_ms":0,"session_csv_saved":false,"session_csv_final":false,"saved_log":true,"ram_samples":0,"log_truncated":false,"ota_idle":true,"ide_ota_ready":true}
```

At uptime 528075ms (~8min48s), AIR17.02°C / RH67.24%, NTC139782.7Ω / nominal17.79°C, difference +0.77°C, both valid, fault=false, heater_command=false, fan0. **Cold electrical/plausibility observation PASS**: no open/short/invalid indication and nominal R/T consistent with near-ambient sensor. No claim of independent absolute temperature calibration, stabilized equilibrium from a single sample, exact package marking verification, or hot thermal qualification. The resistance exceeds the upper 99.9kΩ resistor calibration reference; accuracy there has not been independently measured. All four thermal settings are zero and thermal_limits_valid=false; UI6 intentionally blocks START until coherent settings are supplied. No thermal values approved or selected by this observation. Next: review the actual four thermal settings and safe attended test envelope (TCO105, ASA duct, heater/local NTC relationship, historical data), then verify the OLED edit/save/readback with J5 disconnected. Do not start heating until a separate reviewed authorization and physical prerequisites.

### 28 November 2026 — UI6 thermal settings persistence PASS; proposed AIR55 envelope (not released for heating)

Operator reported setting the four OLED values, then supplied the HTTP fragment verbatim: `"ntc_pause_c":90,"ntc_rearm_c":85,"ntc_fault_c":95,"air_fault_c":60`. After being asked to power-cycle with heater J5 disconnected, operator reported: "ho riavviato e le soglie rimangono, c'è anche `"thermal_limits_valid":true`". PASS for operator-reported NVS persistence and software coherence. Full post-reboot JSON, exact sample time, J5 state and independent physical interlock/START check were not supplied. Operator expressed intent to start the trial; no actual heater run, log or outcome was reported at this checkpoint. The assistant advised not to begin before the physical preflight. No firmware changes.

Engineering question for the proposed next supervised trial: can the current Noctua/ASA configuration reach and regulate AIR55 with the new Vishay NTC, and is any plateau explained by local NTC limiting versus continuous heat demand? Original corrected OEM trial plateaued at AIR49.84 with 3594s commanded ON; Noctua trial was stopped by historical raw-ohm guard at AIR45.22, so its steady-state capacity is unknown. The old D030 90/85°C values were Sanwa-equivalent, not direct Vishay readings; they cannot qualify the current thermal envelope.

| Parameter | Proposed or existing value | Classification / provenance |
| --- | --- | --- |
| AIR target / duration | 55°C / 60min proposed comparison | APPROVED_OPERATIONAL interface range D034; PROVISIONAL_EXPERIMENT duration, same as previous comparative trials |
| AIR hysteresis | 1°C | PROVISIONAL_EXPERIMENT D034 existing 55/54 |
| NTC pause / rearm | 90 / 85°C | PROVISIONAL_EXPERIMENT proposed UI6 values; historical D030 precedent measured nearby plate, not transferable calibration |
| NTC fault / AIR fault | 95 / 60°C | PROVISIONAL_EXPERIMENT proposed, physical safe envelope UNKNOWN / UNQUALIFIED |
| Fan / prerun / cooldown | 100% command / 5s / 90s | PROVISIONAL_EXPERIMENT D034; no tach, no actual airflow proof |
| NTC/AIR stale | 1.5s / 5s | PROVISIONAL_EXPERIMENT existing independent stop checks D034 |
| GPIO watchdog | 20.5s | ELECTRICAL_OR_HARDWARE existing timer LOW path, host verified only; not a periodic heat interruption |
| Cumulative heat cap | none in normal controller | D034 normal duration-controlled cycle, not evidence of physical continuous-use safety |
| TCO | 105°C installed series, reported | ELECTRICAL_OR_HARDWARE per D029; never bypass; exact suitability and body temperature margin unqualified |
| Sanwa plate-contact veto | no probe installed | UNKNOWN / UNQUALIFIED for new geometry; no invented external readings |

**Release blocker / preflight:** with all power removed and heater disconnected, confirm new thermistor is correctly fixed in original sensing site and insulated, heater/TCO series wiring intact, ASA duct secure and clear of hot surfaces and airflow unobstructed. Confirm an independent basis to monitor/bound TCO-body and vulnerable material temperatures in the actual geometry, including the potential hotspot and post-OFF rise. Fan-command percentage is not airflow evidence. No reinstallation of removed Sanwa probe required by this record. The 10°C nominal difference between NTC fault and TCO rating is not a measured physical margin. An actual heated test protocol and release still require a separately agreed safe envelope and verified physical prerequisites; settings are not permission to START. No automatic changes to the chosen settings or existing protections.

### 28 November 2026 — AIR55 Noctua + Vishay UI6, completed 60min; AIR target NOT reached

Operator supplied original `history.csv` in the AIR55 trial context after reporting persistent settings and requesting progression. [Byte-identical original](evidence/thermal/2026-11-28-AIR55-NOCTUA-VISHAY-UI6-raw.csv): 16,168 bytes, 295 data rows + header, SHA256 `76d7ac43eef78af87f9ba3bafda77f5539b375648a14579134a46070108c2774`, verified Git blob `08affa89d62761272b7ff8f8bcc72fe6e8333b8a`. Upload time context 16:30 Europe/Rome; precise wall clock START and STOP unknown. Firmware UI6 explicitly identified in earlier HTTP status, settings pause90/rearm85/hard95/AIR60 reported retained; CSV lacks firmware ID and settings metadata. Inferred AIR55/manual/60min as agreed in chat; actual timer 3600s from first prerun sample. Operator chose to proceed with Vishay as local reference and retained TCO105; no Sanwa contact probe. Preflight completion, exact mount/insulation/airflow, independent TCO/ASA temperature bounds, chamber load, ambient room temperature, physical heater voltage/current, actual fan RPM, manual observations and post-run hardware inspection not supplied. No claim that these were verified or that a prior proposed envelope was physically qualified. Source `a67fda5f2f42e9d3eb46923d9abe072f072e5caa`, CI #45878786080. No firmware or threshold changes in this record.

**Method:** t=(ms-5813768)/1000; reconstruct local NTC nominal Celsius via exactly the UI6 Vishay log-R interpolation from `VishayNtcCurve.h` (CSV already contains corrected ohms; do not apply -6.8mV twice). Sum each interval dt multiplied by preceding heater_command; LogSamplingPolicy captures command/phase changes as well as periodic samples, so duty is an estimate of commanded time, not measured electrical power. Max temperature is sampled max, not unobserved peak.

| Event/time from prerun | AIR °C | NTC Ω | Nominal NTC °C | Observation |
| --- | ---: | ---: | ---: | --- |
| 0 s | 16.23 | 140255.0 | ~17.72 | Fan command 100%, heater OFF |
| 6 s | 16.21 | 140520.0 | ~17.67 | First heater ON |
| 300 s | 28.05 | 11872.8 | 79.77 | ON |
| 557.832 s | 37.11 | 8500.5 | 90.01 | First local NTC pause |
| 562.832 s | 37.22 | 10025.1 | 84.89 | First rearm |
| 600 s | 38.11 | 8652.2 | 89.46 | ON |
| 1200.009 s | 43.95 | 8696.0 | 89.31 | ON |
| 1800.026 s | 45.24 | 9310.9 | 87.18 | ON |
| 2400 s | 45.60 | 8664.3 | 89.42 | ON |
| 2736.370 s | 45.84 | 8395.4 | 90.41 | Max sampled NTC, pause |
| 3000 s | 45.98 | 8586.5 | 89.70 | ON |
| 3546.878 s | 46.18 | 8469.0 | 90.13 | Max AIR |
| 3600 s | 46.17 | 10040.5 | 84.84 | Normal timer OFF, phase4 |
| +30.020 s after OFF | 46.02 | 15722.2 | 71.56 | Fan100 |
| +60 s after OFF | 45.55 | 20221.1 | 64.47 | Fan100 |
| +90.029 s after OFF | 44.89 | 23742.0 | 60.09 | Phase5, fan command0 |

127 local thermostat OFF events and 127 rearms, plus first ON and final timer OFF (128 ON intervals). First ON551.832s; 2828.966s total commanded ON in 3600s (78.58%); final 10min429.496s (71.58%). Typical later ON ~16.5s, OFF ~6s; OFF duration min5s max6.505s excluding timer cooldown. Pause samples 90.005–90.411°C; rearm max84.981°C. AIR rose only 0.57°C from40 to60min. No logged fault, all 295 AIR/NTC valid; max recorded air_age2007ms, ntc_age231ms, loop_gap40ms. RH70.81% initial, min21.31%; RH reduction does not measure drying. No sampled post-OFF rise, but unobserved peaks not excluded. Fan command100% through heat/cooldown and zero at +90.029s. No evidence beyond this final sample.

**Result:** PASS for observed local thermostat hysteresis, normal timer termination and commanded cooldown; **FAIL AIR55 target** (8.82°C short), not proof of autonomous safety. Local NTC regulation is now a demonstrated limiting factor (rather than a latched historical raw-ohm guard). Compare corrected OEM 31 Oct AIR49.84 at near100% commanded duty, initial AIR17.13; old Noctua 22 Nov reached AIR45.22 before raw-ohm fault with initial AIR18.79; different sensor/limits and starting conditions confound fan comparison. At similar ambient, a rough linear heat-loss estimate using final 10min commanded duty 0.7158 and initial AIR16.23 as ambient proxy gives 0.7158*(55-16.23)/(46.18-16.23)=0.927 (~93%); not a validated prediction of attainable AIR55 or permissible NTC, as actual power, heat transfer and room temperature not measured. Raising 90°C pause alone would crowd the 95°C fault; raising hard fault or rerating TCO is not justified by this run. Next engineering decision: assess heat-transfer/airflow and losses to achieve higher chamber temperature without exceeding the presently observed local NTC envelope; compare existing geometry/airflow options and quantify the required duty. Any revised thermal envelope or hot trial requires separate reasoned review and agreement; do not automatically repeat AIR55 or increase temperatures. No Sanwa reinstallation requested. Preserve source, settings, TCO and main unchanged.


**Post-run direction (28 Nov, proposal only):** operator states ventilation cannot be substantially improved and prefers raising the NTC operating limit; willing to replace TCO if necessary. Original OEM reference plate 105/116/118°C for AIR40/50/55 at ambient20°C (historical manual evidence, distinct measurement sites). Last 10min UI6 time-weighted averages from raw CSV: nominal Vishay86.375°C, AIR46.037°C, commanded duty71.583%, initial AIR16.23°C used only as ambient proxy. Illustrative steady-state model (NTC-AIR)/(AIR-ambient)=1.353 estimates mean NTC ~107.5°C at AIR55 and ambient16.23°C, ~102.4°C at ambient20°C. A candidate pause100/rearm95°C would imply roughly 50°C AIR at last conditions if the mean NTC rose by 10°C and the heat-transfer ratio and power allowed it. This is a PROVISIONAL_EXPERIMENT proposal, NOT permission to set or energize: hard NTC fault remains to be determined; current installed 105°C/15A/250V marked one-shot TCO historically reported attached to flex heater with Kapton (closed qualification draft B2), its exact model/continuous rating and actual temperature unqualified. Do not rely on opening the fuse to establish a safe operating limit, bypass it, or automatically fit a higher rating. AIR target55, AIR fault60, fan100%, 5s prerun, 90s cooldown, 1°C AIR hysteresis, 1.5/5s stale and 20.5s watchdog remain the existing D034/28-Nov settings/provenance, no changes authorized. Assess independent thermal cutoff and ASA/material temperature bounds before agreeing a revised envelope. No repeat of prior AIR55 trial merely to gather the same data. No new firmware or durable decision approved.

### 6 December 2026 — AIR55 / NTC100 comparative trial, proposed after TCO replacement

Operator reports new TCO installed and requests this attended trial. Intended component is G4A00152C (D027); actual marking, insulation and attachment not independently confirmed. Existing HOT-261126-UI6 source a67fda5f2f42e9d3eb46923d9abe072f072e5caa, CI #45878786080; pre-protocol branch HEAD fd6fcf323f7e070ea54a03c5f65609ef4b1ce9a8. No source or calibration change. Question: does raising the local thermostat by 10°C improve the AIR46.18°C plateau and duty observed on 28 Nov? Same Noctua/ASA geometry, SHT45 and directly mounted Vishay; empty chamber, normal enclosure, same 60min comparison. Estimated AIR near 50°C at comparable ambient, not a guaranteed outcome.

| Parameter | Previous → candidate | Provenance |
| --- | --- | --- |
| NTC pause / rearm | 90/85 → 100/95°C | PROVISIONAL_EXPERIMENT, 28 Nov data and model above |
| NTC hard fault | 95 → 105°C | PROVISIONAL_EXPERIMENT, retains prior 5°C separation above pause (observed previous maximum 90.41°C); not a qualified material limit |
| AIR target / fault | 55/60°C unchanged | APPROVED_OPERATIONAL interface range D034; PROVISIONAL_EXPERIMENT fault ceiling |
| AIR hysteresis / duration | 1°C / 60min unchanged | PROVISIONAL_EXPERIMENT comparative run |
| Fan / prerun / cooldown | 100% / 5s / 90s unchanged | PROVISIONAL_EXPERIMENT D034, actual RPM not sensed |
| Sensor stale / watchdog | NTC 1.5s, AIR 5s, GPIO 20.5s unchanged | PROVISIONAL_EXPERIMENT sensor guards; ELECTRICAL_OR_HARDWARE implemented GPIO timer, host verified |
| Cumulative ON budget | none | D034 normal duration-controlled cycle |
| TCO | 105 → intended G4A00152C Tf152/Th137/Tm205°C, recommended continuous body <=127°C; 5A/24V DC | ELECTRICAL_OR_HARDWARE D027; operator reports replacement, exact identity/mount and body thermal margin pending |
| External plate probe / actual material and TCO temperature | Sanwa removed; no independent measured values | UNKNOWN / UNQUALIFIED; NTC is not TCO-body or duct temperature |

Source review: ThermalSettings.h permits NTC 20–150°C and requires rearm<pause<fault and AIR fault>target; HeaterProductAir.h retains independent latched fault and stale checks. 95/100/105 and 55/60 satisfy software coherence by inspection; no new execution/CI claimed. Physical preflight before START: power isolated, verify actual G4 identity, secure insulated series mounting and NTC attachment, duct clear of heater, unobstructed actual airflow, and a means to assess vulnerable material/TCO temperatures without disturbing assembly; no Sanwa reinstall required. Do not start if any prerequisite fails or temperature margin cannot be bounded. In standby enter candidate thresholds and read back thermal_limits_valid=true and valid sensors. User local START only, continuous attendance, no unattended operation. Observe AIR/NTC and actual fan at start, first local pause, 10/20/30/45/60min and until cooldown ends; STOP on fan failure, abnormal heating/odor/deformation, unexpected NTC rise, fault, or material concern; isolate power if heater does not stop or electrical hazard. Do not restart after a fault. Save original final history.csv after 90s cooldown (session_csv_final=true), expected path docs/evidence/thermal/2026-12-06-AIR55-NTC100-UI6-raw.csv; record initial AIR, ambient, actual TCO marking and preflight, anomalies, max AIR/NTC, time/duty, pause/rearm, post-OFF trend and missing observations. Candidate is not production approval. Physical preflight and specific envelope acceptance remain with operator; no physical run yet recorded.

### 6 December 2026 — AIR55 NTC100 completed, target not reached

Operator reports installing new TCO after D027 selection (G4A00152C intended; actual marking, insulation and local TCO/ASA temperature not independently verified). Protocol commit 61d9fe95; UI6 source a67fda5f2f42e9d3eb46923d9abe072f072e5caa, prior CI #45878786080. Intended settings 100/95/105/60°C, AIR55, 60min; UI6 and settings inferred from test context, no fresh status JSON, CSV lacks build/settings metadata. Initial attempt inadvertently used 12V supply: at approximately 10min AIR22.7°C, NTC42.9°C, 46.33kΩ, RH57.4%, heater command ON/fan100%; operator identified wrong supply and stopped/restarted with 24V. Excluded from comparative results; no raw CSV supplied for 12V. Nominal resistive power at half voltage is one quarter, not measured power.

24V restart: operator dashboard snapshots ~10min AIR39.5/NTC93.3°C, 7.68kΩ, RH31.5%, ON; ~20min AIR48.2/NTC97.9°C, 6.65kΩ, RH22.3%, ON; ~30min AIR49.4/NTC99.2°C, 6.38kΩ, RH20.5%, OFF waiting NTC; fan command100% each. Screenshot times approximate; CSV is chronological authority. Operator uploaded history (1).csv after completed run, 6 Dec evening Europe/Rome; exact wall clock start unknown. [Byte-identical original](evidence/thermal/2026-12-06-AIR55-NTC100-UI6-raw.csv) 10,178 bytes, 185 data rows, SHA256 32220c82b0dcbc63a3af2260950ade4c03d6b762bc95e33dde8a0f3d65fcafb5, Git blob ff839a797f8f68248d929a3f634dee87ec137757, archive commit d0e0887266ab37a531cbe6a1af3339bc65a4c50c. Supply voltage/current, room ambient, chamber load, physical preflight, actual airflow/RPM, local material/TCO temperatures and post-test inspection not supplied; no Sanwa installed.

Method: t=(ms-5375485)/1000; nominal NTC Celsius reconstructed from corrected resistance via firmware/VishayNtcCurve.h log-R interpolation, no further ADC correction. Integrate preceding heater command over each interval; sample-weighted means use zero-order hold, event-based sampling biases mean NTC (not true continuous temperature). Values:

| t (s) | AIR °C | NTC °C | Event |
| ---: | ---: | ---: | --- |
| 0 | 17.47 | 18.28 | prerun |
| 6 | 17.48 | ~18.27 | first ON |
| 600 | 39.75 | 93.32 | ON |
| 902.337 | 45.50 | ~100.06 | first NTC pause |
| 1200.002 | 47.89 | 98.95 | ON |
| 1800.028 | 49.30 | 99.69 | ON |
| 2400 | 49.72 | 100.02 | OFF |
| 2907.408 | 49.86 | 100.40 | max sampled NTC (6163.3Ω) |
| 3000 | 49.96 | 98.79 | ON |
| 3544.625 | 50.31 | ~94.71 | first max AIR |
| 3600.013 | 50.25 | 99.10 | timer OFF |
| +30 | 50.19 | 80.07 | fan100 |
| +60 | 49.69 | 71.47 | fan100 |
| +89.962 | 48.96 | 65.92 | fan command0 |
| +120 | 47.77 | 64.56 | complete |

69 local pause/rearm pairs; 3217.267s commanded ON / 3600.013s (89.37%); last600s 506.819s (84.47%). Last10min sample-hold means AIR50.151°C, nominal NTC95.861°C. RH62.19→18.48% minimum. All sensor-valid flags1; no logged pulse/NTC fault; max air_age3720ms, ntc_age495ms, loop_gap1817ms (single observed long gap at t1163.962s, no logged fault; investigate only if recurrent). Normal timer and commanded cooldown observed. No sampled post-OFF rise. AIR55 FAIL, local thermostat/timer/cooldown behavior PASS within observed scope. AIR max +4.13°C versus 28 Nov, initial AIR +1.24°C, so improvement not purely attributable to limit change. Also +0.47°C versus 31 Oct corrected OEM fan run. Still locally limited; final duty rose from71.58% to84.47%. Linear loss estimate using starting AIR as ambient proxy: duty needed at AIR55 ≈0.8447*(55-17.47)/(50.151-17.47)=0.970 (~97%); available nominal power margin narrow, no guarantee at cooler ambient. Local heat-transfer estimate (95.861-50.151)/(50.151-17.47)=1.399 predicts mean NTC~107.5°C at AIR55; previous run independently estimated similar value. A pause near112°C (mean about107–108°C if similar hysteresis) is a candidate for engineering review, not approved for heating. Review actual material/TCO margin and available heater power before a single useful target-capable test; retain current settings pending review. No firmware or durable design decision changed.

### 7 December 2026 — AIR55 full-duty test, near target

Operator supplied history (2).csv on 7 Dec (Europe/Rome); exact run date/start wall time not supplied. Context: proposed NTC112/107/117, AIR55/60, 60min on UI6 after the 6 Dec run; exact applied thresholds, firmware readback and supply voltage/current not supplied in this session. No separate pre-run protocol was committed for this specific session: the candidate was discussed in chat and in the previous ledger result; this retrospective record does not establish that the preflight or authorization gates were satisfied. No source change. Operator reports SANWA RD701/K probe relocated to electronics compartment (not heater): compartment follows AIR trend, max 55°C; exact probe mounting and individual readings/times, measurement uncertainty and local PCB component temperatures not supplied. Intended noncontact air measurement, not a component case/junction measurement. No independent TCO/ASA temperature measurement.

[Original CSV](evidence/thermal/2026-12-07-AIR55-NTC112-UI6-raw.csv) 3,870 bytes, 67 data rows, SHA256 9a470b3e578804ad8ca40842c2bb823614a8d20f43729754c939e501cc4c7113, Git blob 63b666642abf88ef8f539fd683b67855b2e59f49, archive commit 5fb807a03d0ed40f4959ef9ded3eca7c96d7617d. Method: t relative to first sample (1769733ms), nominal Celsius via firmware Vishay log-R interpolation, heater command integrated over subsequent intervals (not measured power).

| t (s) | AIR °C | NTC °C | Event |
| ---: | ---: | ---: | --- |
| 0 | 17.37 | 18.11 | fan prerun |
| 6 | 17.40 | ~18.10 | heater ON |
| 600 | 39.71 | 92.49 | ON |
| 1200 | 48.63 | 102.44 | ON |
| 1800 | 51.85 | 106.24 | ON |
| 2400 | 53.16 | 107.54 | ON |
| 3000 | 53.80 | 108.24 | ON |
| 3420 | 54.18 | 108.96 | max sampled AIR |
| 3540 | 54.11 | 109.08 | max sampled NTC (4768.7Ω) |
| 3600 | 54.16 | 108.94 | timer OFF |
| +30.006 | 53.98 | 88.37 | fan100 |
| +60.010 | 53.46 | 77.84 | fan100 |
| +90.010 | 52.60 | 71.49 | fan0 / complete |
| +120.018 | 51.27 | 70.06 | complete |

3594.000s uninterrupted heater command ON (99.833% including prerun, 100% final10min); zero local or AIR pauses. Last10min sample-hold means AIR54.036°C, nominal NTC108.666°C. Sensor valid throughout, no logged faults, max air age1820ms, NTC age240ms, loop gap40ms. RH59.23% initial, min16.18% during cooldown (not a direct drying effectiveness measurement). Timer/cooldown behavior observed; no sampled post-OFF rise, but 60s heating sample intervals do not establish true peak. AIR55 strict target NOT reached; within 0.82°C of requested target, +3.87°C vs 6 Dec, +8.00°C vs 28 Nov. The former local limit is no longer the observed bottleneck; raising pause from proposed112 to115 cannot increase commanded duty beyond 100%. AIR increased only 0.36°C in final10min; simple exponential fits of later portions suggest asymptote around54.4–54.7°C under the observed conditions, not guaranteed steady state or universal maximum. Starting AIR is not an independent ambient reading. No need to pursue 115°C for this purpose; retaining candidate envelope is not a permanent approval. A warmer room may reach AIR55 at the same power; exact target regulation at55 not yet demonstrated, nor autonomous long-cycle safety. PCB air max55°C is a useful first measurement, not component temperature or worst-case summer qualification. Proposed next step: close practical thermal characterization without further threshold increases; review electronics thermal margin (especially OLED exact module, buzzer, local power components, longer hot cycles) and verify actual closed-loop control/fault behavior at a reachable AIR target rather than repeating an identical full-duty test. D027 TCO margin and duct temperature remain unqualified. No durable design decision or firmware change made.

### 7 December 2026 — loaded PLA+ AIR50 commissioning proposal (not yet run)

Question: can the same Noctua/ASA/Vishay assembly regulate AIR50 with one eSUN PLA+ spool, after the empty AIR55 test reached54.18°C at 100% commanded duty? This is a loaded regulation/thermal-margin test, not yet a certified drying cycle. eSUN's exact PLA+ product guidance is 50°C for8–12h (https://www.esun3d.com/pla-pro-product); the first loaded commissioning proposal is 120min to observe warm-up and a meaningful hold, not a claim of fully dried filament or an arbitrary heater-energy cap. A full supervised drying run may follow independent thermal qualification. Existing HOT-261126-UI6 source a67fda5f2f42e9d3eb46923d9abe072f072e5caa, CI #45878786080; pre-proposal HEAD 4939f1062fb71f94096bcc3fe1bacdeaac19a3e2. No firmware changes.

| Parameter | Candidate | Classification / provenance |
| --- | --- | --- |
| AIR target / duration | 50°C / 120min | PROVISIONAL_EXPERIMENT: eSUN PLA+ drying temperature, loaded thermostat and approximately one-hour hold objective |
| NTC pause / rearm / hard | 112/107/117°C | PROVISIONAL_EXPERIMENT prior candidate from 6 Dec; no increase; actual last-run values not read back, physical material margin remains unqualified |
| AIR fault / hysteresis | 60°C / 1°C | PROVISIONAL_EXPERIMENT existing UI6 configuration; air fault is not a PLA-specific safety limit |
| Fan / prerun / cooldown | 100% command / 5s / 90s | PROVISIONAL_EXPERIMENT D034, RPM not sensed |
| Sensor stale / watchdog | NTC1.5s, AIR5s, GPIO20.5s | existing provisional sensor checks and implemented independent timer, host verified |
| Cumulative ON budget | none | D034 normal duration-controlled cycle, no physical continuous-use qualification |
| TCO | intended G4A00152C Tf152/Th137/Tm205°C, recommended continuous body <=127°C, 5A/24V DC | ELECTRICAL_OR_HARDWARE D027; operator reports replacement, actual body temperature unknown |
| PCB compartment air / abort | previous observed55°C; stop at60°C for proposal | MEASURED_CHARACTERIZATION operator SANWA report; PROVISIONAL_EXPERIMENT manual veto from prior electronics assessment, not component rating |
| Local filament, TCO, duct and component temperatures | no independent measurements yet | UNKNOWN / UNQUALIFIED; AIR/NTC/SANWA compartment not interchangeable |

Preflight with power isolated: confirm unchanged insulated series TCO/NTC installation, 24V original supply, unobstructed actual fan airflow and spool clearance from heater/duct; confirm independent material/TCO margins and exact OLED/electronics suitability before multi-hour heating. Retain all independent protections. SANWA RD701/K remains in electronics compartment, free-air bead not touching PCB or metal. One ordinary spool in normal closed configuration, no added desiccant for comparison; preserve normal moisture outlet/air path; record spool mass/type and initial conditions if available. In standby confirm UI6 and exact four thermal thresholds via /api/status (thermal_limits_valid=true, valid sensors); user to explicitly agree and complete physical preflight before local START. No unattended operation. Record initial AIR/RH/NTC and SANWA; at first AIR50 transition and subsequent AIR49 rearm, and at30/60/90/120min, record SANWA and any visible filament/spool abnormalities. STOP if SANWA reaches60°C, airflow lost, abnormal odor/deformation, unexpected temperature rise/fault, or material concern; isolate power if heater fails to stop. After normal timer or STOP record post-OFF trend and 90s cooldown; save final CSV via /api/last-test.csv once session_csv_final=true, record log_truncated and ram_samples. ThermalLog.h capacity1400, 60s baseline plus transitions: a loaded thermostat may overflow even though baseline fits; preserve separate timestamped observations if flagged, no live CSV streaming during heat. Expected raw path docs/evidence/thermal/2026-12-07-PLAplus-AIR50-UI6-raw.csv (actual run date may differ). Success in this scope: AIR reaches50 and demonstrably cycles OFF at50 and ON at49, meaningful stable hold, normal timer/cooldown, no faults, acceptable observed PCB margin and spool condition. If evaluating drying quantitatively, weigh same spool cold before/after with adequate balance resolution and/or compare identical print samples; RH fall alone is not water removal. No full drying or autonomous safety claim. Pending user approval and physical preflight; no test run recorded.

### 7 December 2026 — loaded PLA+ AIR50 two-hour run

Operator reports completing a cycle with eSUN PLA+ spool. Prior protocol commit 7f3c0b59; intended UI6 source a67fda5f2f42e9d3eb46923d9abe072f072e5caa, AIR50/120min and 112/107/117/60°C settings; actual firmware/threshold readback, supply measurement, preflight, spool mass/material and SANWA electronics-compartment measurements for this loaded run not supplied. No claim these were confirmed. During/after the session Wi-Fi disconnected (exact time unknown). Operator reported COMPLETE, then STANDBY OLED “Go to 192.168.4.1”; access via home network failed, connection to dryer AP also failed. After advised reboot operator supplied saved CSV, consistent with LittleFS persistence; no proof of root cause, no network logs or router details. No physical fault in CSV.

[Original CSV](evidence/thermal/2026-12-07-PLAplus-AIR50-UI6-raw.csv) 7324 bytes, 127 rows, SHA256 f9aab98fd1d6d215478d36f9aea60d1ee43ba74b77b13e2d86f70fec76bf4605, Git blob a22390277195a948c0479b36f82d4491dc5e1748, archive ebd2b9fa935eef1dfe610357d76ae0d734f89c67. Received 7 Dec ~17:21 Europe/Rome context, exact start time not known. t=(ms-13851819)/1000. NTC derived from corrected resistance via nominal Vishay log-R interpolation. Magnus e_s=6.112*exp(17.62*T/(243.12+T)) hPa, e=e_s*RH/100; dew=243.12*ln(e/6.112)/(17.62-ln(e/6.112)); AH=216.7*e/(273.15+T) g/m³; approximate derived local air quantities, not independent sensor data or integrated water removal.

| t (s) | AIR °C | NTC °C | RH % | Dew °C | AH g/m³ |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 18.95 | 19.25 | 56.09 | 10.00 | 9.09 |
| 600 | 30.57 | 86.37 | 52.76 | 19.83 | 16.47 |
| 1200 | 37.06 | 94.66 | 46.42 | 23.67 | 20.38 |
| 1800 | 40.67 | 98.02 | 42.70 | 25.53 | 22.51 |
| 2400 | 41.77 | 100.85 | 42.82 | 26.56 | 23.85 |
| 3600 | 45.23 | 103.64 | 38.63 | 27.88 | 25.49 |
| 5400 | 47.89 | 105.77 | 35.24 | 28.64 | 26.41 |
| 6600 | 48.87 | 106.86 | 33.43 | 28.58 | 26.24 |
| 7200 | 49.23 | 106.91 | 32.65 | 28.48 | 26.07 |
| 7230.032 | 49.17 | 86.93 | 32.45 | 28.32 | 25.84 |
| 7260.032 | 48.90 | 78.06 | 32.32 | 28.02 | 25.41 |
| 7290.032 | 48.53 | 72.63 | 32.31 | 27.70 | 24.96 |
| 7320.032 | 47.73 | 71.17 | 33.52 | 27.64 | 24.93 |

Heater command ON continuously t6–7200 (7194s,99.917% including prerun,100% final10min); zero thermostat pauses; all validity flags1; no logged pulse/NTC faults; max loop gap40ms, air age2010ms, NTC age470ms. NTC max107.21°C at min5036.2Ω. AIR max49.23 at timer OFF; +0.36°C final10min, still rising. Fan command100 through cooldown, zero at +90.032s. No sampled post-OFF rise. AIR50 strict target NOT reached; AIR thermostat cycling NOT physically demonstrated in this run. Normal timer/cooldown and saved CSV recovery observed. Compared with prior empty full-duty AIR55 trial (45min~53.5°C), loaded response considerably slower despite slightly warmer starting AIR; initial conditions not fully controlled, cannot isolate thermal mass vs moisture evaporation vs airflow/heat losses. RH initially peaks59.79% at3min, then declines; local vapor density increases 9.09→26.07g/m³ and dew10→28.48°C, consistent with moisture release from spool/filament or other internal source; not proof of total water removed or fully dry PLA+. AH max26.43g/m³, dew max28.67°C. No independent spool mass or print result. A 15–20% RH target is not an eSUN acceptance criterion; absolute humidity/dew trends and drying duration/print quality are more useful. No further NTC increase justified because full duty. Next: diagnose and fix Wi-Fi recovery in existing experimental branch with nonheating tests; retain actual thermal evidence, then verify reachable AIR setpoint and long-cycle/material/electronics margins. No firmware changes in this record.

### 10 December 2026 — second loaded PLA+ AIR50 run

CSV supplied 10 Dec; actual date/time of run not embedded. Context indicates planned repeat with silica gel and previously dried PLA+ spool, but actual silica presence, quantity, regeneration, mass change, spool identity, supply, preflight, exact thresholds/build and SANWA readings not explicitly confirmed. No new protocol was committed before this repeat. No new heating authorized by this analysis.

[Original CSV](evidence/thermal/2026-12-10-PLAplus-AIR50-second-raw.csv): 7545 bytes, 134 records, SHA256 e146b8601272ee467b40c7836a9270df916dd7eb17bded6f219fd63a19fc8a0a; Git blob 331d71ec3359dbca5b9a599f3921afdd3d423ed8 verified before archive commit 07bca8d816200c382c6212031679c5771905737e. Time origin ms11516; NTC derived from VishayNtcCurve.h nominal log-R interpolation; humidity derived using same Magnus formula as first loaded run.

| Elapsed min | AIR °C | RH % | NTC °C | Dew °C | AH g/m³ |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 18.51 | 42.24 | 19.23 | 5.43 | 6.67 |
| 10 | 31.81 | 38.91 | 87.90 | 16.11 | 12.98 |
| 20 | 38.62 | 33.00 | 95.40 | 19.47 | 15.69 |
| 30 | 42.18 | 30.39 | 99.04 | 21.21 | 17.27 |
| 60 | 47.11 | 28.27 | 104.11 | 24.23 | 20.42 |
| 90 | 49.82 | 27.56 | 106.90 | 26.09 | 22.62 |
| 120 | 48.60 | 27.60 | 84.52 | 25.09 | 21.39 |
| 122 | 46.58 | 29.03 | 60.44 | 24.22 | 20.44 |

First loaded physical AIR50 target-triggered OFF/49 rearm demonstrated three times (command, not independently measured heater current):
| OFF elapsed s | AIR OFF °C | ON elapsed s | AIR ON °C | OFF duration s |
| ---: | ---: | ---: | ---: | ---: |
| 5480.408 | 50.00 | 5583.298 | 48.99 | 102.890 |
| 6311.308 | 50.01 | 6416.199 | 48.98 | 104.891 |
| 7065.584 | 50.02 | 7174.510 | 48.99 | 108.926 |

First target at 91min20s; regulation observed for remaining 28min40s, not an eight-hour hold. Sampled minimum after first rearm 48.02°C; AIR max50.02°C; NTC max107.02°C (5063.8Ω), no NTC threshold changes justified. 6877.293s commanded heat over7200s=95.52%; all sensor validity flags1, both fault columns0, max loop gap1ms, AIR age2008ms, NTC age497ms. Timer OFF at7200s; fan command100 until7289.999s then0, last sample7320s. No logged fault. Target cycling, timer/cooldown command sequence PASS limited to observed run. Physical autonomous safety still unqualified.

Comparison with original 7 Dec first loaded CSV: initial AIR18.95 vs18.51°C, initial RH56.09 vs42.24%, initial AH9.09 vs6.67g/m³; AIR at60min45.23 vs47.11; final AH26.07 vs21.39g/m³ (-17.95%), dew28.48 vs25.09°C, RH32.65 vs27.60%. Peak AH22.90g/m³ at6311.308s, dew26.31°C. Faster heating/lower vapor density observed; no causal isolation of desiccant effect, since initial moisture conditions differ and spool previously heated. Cannot derive absorbed water or certify filament dry. Actual silica setup and PCB temperature remain missing. No Wi-Fi behavior documented for this repeat; prior reconnection defect remains open. Next priority remains cold Wi-Fi recovery diagnosis. No firmware changes or durable operational limits approved.

### 15 December 2026 — six-hour AIR50 loaded cycle

CSV received 15 Dec; no absolute timestamp in CSV. Context is proposed six-hour loaded PLA+ cycle with regenerated ISOLATECH orange-to-green silica gel, but actual spool identity, silica mass/regeneration/weight change, actual firmware/build, threshold readback, supply and preflight not supplied. Subsequent operator clarification: silica was not weighed; SANWA electronics compartment air temperature was like chamber AIR (approximately 50°C during regulation, no independent numeric maximum or time series supplied); no Wi-Fi problems experienced during this run. No controlled reconnect test was reported. No new protocol was committed before this run; no operating limits approved.

[Original CSV](evidence/thermal/2026-12-15-PLAplus-AIR50-6h-raw.csv): 23614 bytes, 420 records, SHA256 9e19ab6e6101a7af606c44399fa708c95954d074f8d7b2551e590f6e1d092caa, Git blob f0b42b851fef0f18784b6b53ad121a42610a0f58 verified against original before archive commit fe3d819144318eab69a0563ead70aa3b5d551678. Time origin ms56429. NTC nominal log-R interpolation per VishayNtcCurve.h. Humidity derived using prior Magnus equations; hourly means time-weighted with last sample held until next sample, not simple row averages.

Initial AIR17.98°C/RH46.18%. First AIR target-triggered OFF at5372.956s (89min33s). 26 thermostat OFF/ON pairs; OFF50.00–50.03°C, rearm48.94–49.00°C, sampled minimum after first target48.06°C. AIR max50.03°C, nominal NTC max106.42°C (5154.4Ω); commanded ON18629.139s/21600s=86.246%; all validity flags1, both fault columns0, max loop gap40ms, AIR age2008ms, NTC age488ms. Timer OFF at21600s (AIR49.19°C, RH24.39%, AH19.44g/m³, dew23.52°C). Fan command100% during heat and until21689.999s, then0; final sample21720s. Sampled post-OFF AIR peak49.24°C. Commands are not independently measured heater current/airflow. Observed six-hour regulation and timer/cooldown PASS; not proof of component safety or unattended qualification.

| Hour | AIR mean °C | RH mean % | AH mean g/m³ | Dew mean °C | Heater command duty % |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 39.102 | 34.078 | 16.644 | 20.047 | 99.8 |
| 2 | 48.846 | 28.167 | 22.092 | 25.636 | 91.1 |
| 3 | 49.003 | 27.786 | 21.954 | 25.539 | 84.1 |
| 4 | 49.049 | 26.655 | 21.107 | 24.879 | 81.0 |
| 5 | 49.054 | 25.519 | 20.213 | 24.155 | 81.1 |
| 6 | 49.045 | 24.622 | 19.494 | 23.553 | 80.3 |

For a same-temperature comparison, use samples at thermostat OFF rather than arbitrary timer endpoints: first OFF at89.55min AH22.973g/m³; peak at103.9684min AIR50.00°C RH27.83%, AH23.039g/m³, dew26.411°C; final thermostat OFF at352.896min AIR50.01°C RH24.17%, AH20.018g/m³, dew24.049°C. AH reduced13.11% from peak; after peak, all 24 subsequent OFF samples decrease monotonically. Last-hour mean still decreasing; no demonstrated dry endpoint. Peak AH in prior two cycles was at93 and105min; this run corroborates timing and shows a sustained decline at comparable AIR. No mass balance or controlled silica comparison; reduced chamber vapor density is not direct measurement of spool moisture or silica uptake. No proof that the spool is fully dry. The remaining electronics/TCO/material margin and Wi-Fi recovery work must not be inferred from this CSV. No firmware changes or new heating authorization.

## Latest completed physical sessions and candidate

| Session | Protocol / source identity | Evidence and result |
| --- | --- | --- |
| **22 Nov 2026, Noctua+ASA AIR55 attempted run — ABORTED** | Operator read on-device `HOT-261031-N8580` after test. Same historical 85/80 firmware code as 31 Oct OEM baseline, but the actual binary hash not measured. | [Original 185-record CSV](evidence/thermal/2026-11-22-AIR55-NOCTUA-ASA-FAULT-raw.csv), **10,302B, SHA256 `d6d7ac62ac231c95a067309c837d5d34ad74463e93bc7e96e2e53e9fab60fdc2`**; [Sanwa manual column E](https://docs.google.com/spreadsheets/d/1I5utkzGP1zvD168jLghpYB_y_myGjxMb1ccLens4Cks/edit?gid=525622499), no new photos. Device selected AIR55°C/60min, command fan100%, HEATER ON from197300ms to1017069ms (~13m39.8s), then **latched NTC R LIMIT (pulse_fault6)** at R7089.7Ω, AIR45.22°C; subsequent AIR peak45.47°C, NTC rebounded as it cooled. Sanwa column E: 19°C initial, 78°C at minute12; OEM 31 Oct same minute Sanwa78°C with ~11.15kΩ vs ~7.55kΩ Noctua. Source mismatch not explained. User also reported ~76°C at fault without synchronized time; do not substitute for the minute12 entry or invent a peak. No autonomous safety PASS, no full60min result. |
| **HOT-261031-N8580, second completed AIR55 31 Oct, FAN CORRECTED** | [Raw747-row CSV](evidence/thermal/2026-10-31-AIR55-FAN-CORRECTED-raw.csv), [full37+4 Sanwa readings, timestamp alignment and old/new comparison](evidence/thermal/2026-10-31-AIR55-FAN-CORRECTED-PHYSICAL-SESSION.md), same experimental source `1cd96dd7` / CI#41142714373, old comparison in same Google Sheet (B old, C new). Raw **40,938 bytes; SHA256 `52b00f8ec6ecc367e97f647141bfb5d6f1b6bc77dc48e4f11633f275f44d6454`**, Git blob `b15d351f96f9189f50d468c0881cb49fdbc79de2`. | **AIR55 NOT reached**, max49.84°C (49.82°C at OFF), 3594s HEATER ON commanded, fan100% & postOFF90s, no faults or NTC/AIR cut-offs. Sanwa max89°C from40–60min, **manual85°C veto crossed at20min and exceeded afterwards**, NTC min8016.5Ω. Correcting fan orientation raised observed AIR max from45.84→49.84°C, but ambient/probe biases not controlled. TCO105 body and safety not qualified. Next is independent nonheating diagnosis of ~50°C plateau, no threshold creep. |
| **HOT-261031-N8580, first AIR55 run 31 Oct — FAN REVERSED (later identified)** | [Original747-row CSV](evidence/thermal/2026-10-31-AIR55-N8580-raw.csv), [37+4 Sanwa chronological readings and paired NTC/AIR analysis](evidence/thermal/2026-10-31-AIR55-N8580-PHYSICAL-SESSION.md), experimental code [CI#41142714373](https://github.com/alessandrocardelli/filament-dryer-monitor/actions/runs/41142714373), source1cd96dd7, PR18 DRAFT. CSV no build-ID. | **AIR55 NOT reached**, max45.84°C, Sanwa max83°C, embedded NTC min7920.4Ω. Heater commanded ON **one continuous3594s window**, normal timer OFF at60min and fan90s cooldown; no fault. **NTC local7120Ω stop/rearm not observed**. Ambient estimated16–17°C, enclosure empty; independent RPM/current/hotspot data missing. Original **41,578 bytes; SHA256 902948a50d920feb1b11af65cbff4982636108ce481a55c66c7d3f3c8b4ab8b4**. Next is real power/heat/safety feasibility review, not repeated short heat tests. |
| **HOT-261030-SANWA AIR55, physical session 30 Oct** | [Original 850-row CSV](evidence/thermal/2026-10-30-AIR55-SANWA-raw.csv), user60min AIR55, [all 37 Sanwa readings + original context and complete analysis](evidence/thermal/2026-10-30-AIR55-SANWA-PHYSICAL-SESSION.md), source CI#41128992631, branch experiment PR18 DRAFT | **AIR target55 NOT reached**: SHT45 max41.16°C/last41.12°C, independent Sanwa plate max69°C, 146 ON fronts, 145 times forced20s OFF plus artificial NTC >=13.73kΩ restart. No NTC9.81kΩ thermal pause observed (min11.727kΩ), no logged faults. Original CSV preserved SHA256 `5cbb1235ff14cb319de943aeb5b45cb6202c1bac61eb3ad005e7bd61c0c720da`; postheat tail missing. Only next: HOST design of continuous NTC+AIR thermostat with independent watchdog, no unchanged hot re-test. |
| S9A | [Original protocol](STEP09_REAL_HEAT_AIR_FEEDBACK_PROTOCOL_2026-10-27.md), HOT-261027-S9A, archived source608c8fb8 | [Raw778 samples](evidence/thermal/2026-10-27-S9A-raw.csv), [complete Sanwa record](evidence/thermal/2026-10-27-S9A-PHYSICAL-SESSION.md), [analysis](evidence/thermal/2026-10-27-S9A-analysis.md). Physical run performed;120s cumulative budget ended below25°C; air peak22.97°C. Not thermostat target PASS. |
| S9B180 | [Original protocol](STEP09B180_OTA_FLASH_AND_TEST_2026-10-27.md), HOT-261027-S9B180 / H27-B180, archived source2cefe180 | [Raw1067 samples](evidence/thermal/2026-10-28-S9B180-raw.csv), [all Sanwa readings/analysis](evidence/thermal/2026-10-28-S9B180-PHYSICAL-SESSION.md), [recovered device status and full events](evidence/thermal/2026-10-28-S9B180-FAULT-RECOVERED.md). Physical run ABORTED; confirmed AirStale4, target25°C missed. Old unknown-fault text is superseded by recovered evidence. |
| STEP10A (operator report 29 Oct; firmware ID to confirm) | [Original protocol](STEP10A_HEATER_AND_LOGGING_TEST_2026-10-28.md), candidate HOT-261028-S10A25 / H28-S10A | [Original observation and code analysis](evidence/thermal/2026-10-29-STEP10A-OPERATOR-STOP.md): ~cycle19 HEATER OFF persisted, operator powered down. Firmware identity, phase, fault, Sanwa, NTC, air, cooling state, CSV all **unknown**. Not PASS; **do not repeat just to obtain CSV**. |

| **STEP10B (29 Oct 2026, PHYSICAL RUN)** | [Single original protocol](STEP10B_AIR_DEMAND_AND_CSV_TEST_2026-10-29.md), firmware status `HOT-261029-S10B25` / OLED build `H29-S10B`, source on experiment PR#18 | [Original unedited CSV 976 samples /55,054 bytes, 15 cols](evidence/thermal/2026-10-29-STEP10B-raw.csv), SHA256 `f587c40055cdac6103ff0b422f6244453a55ad1221a89f6d4813a8d989adf953`; [full operator Sanwa/status and event analysis](evidence/thermal/2026-10-29-STEP10B-PHYSICAL-SESSION.md). 21 ON fronts /213.939s command, air17.28→max25.10°C, Sanwa plate38–39°C, no faults, stopped at720s one-shot. **Target reached; full thermostat OFF-at25, ON-at24 NOT observed, no autonomous V1 PASS**. |

All raw file sizes, row counts and computed hashes are in [consolidation audit](BRANCH_CLEANUP_2026-10-29.md), including the explicit S6C legacy hash discrepancy. Never infer wall-clock test time from `millis()` or a protocol filename. S7U report arrived27 October; exact session timestamp was not independently supplied.

## Catena degli esperimenti e materiali realmente disponibili

| Fase | Data / firmware | Profilo eseguito o previsto | Misure fisiche già note | Sorgente dati e limiti | Decisione |
| --- | --- | --- | --- | --- | --- |
| Prima fase impulsi chiusa | 24 ott 2026, `PULSE-241024-R1` | Tre impulsi molto brevi, box chiuso | Sanwa 19→23°C; test segnalato PASS | Leggere report `docs/FIRST_CLOSED_HEATER_PULSE_TEST_2026-10-23.md` e PROJECT_STATE; non risulta qui un CSV grezzo verificato | Collaudo breve non da ripetere |
| **S6A** | 25 ott 2026, `HOT-251025-S6A` | Fan comando40%, max4×10s | Sanwa locale 18→40°C; SHT45 aria 18.51→19.52°C; min NTC49.04kΩ; 411 campioni su141.542s | [Analisi S6A nel ramo operativo](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/badf8dc30b9f16949a406feee80fff9a21edbcd7/docs/STEP06_REAL_HEAT_RESULTS_AND_WEB_2026-10-25.md); CSV originale allegato alla vecchia chat, **non verificato come file raw in repo** | Superato per caratterizzazione limitata; NON prova setpoint |
| **S6C** | 25 ott 2026, `HOT-251025-S6C` | Fan comando100%, 6×20s ON max, gap12s | Sanwa 18°C iniziale, max53°C durante HEAT, 30°C a fine cooling; SHT45 18.64→22.57°C ultimo HEAT OFF→23.98°C fine log; NTC 131.95→min30.32kΩ; 652 campioni/275.664s | [CSV grezzo S6C — path verificato sul branch S7G](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/ab17acf4e816a32cc58a4e1d6735ad0c1cb0cdf4/docs/evidence/thermal/2026-10-25-S6C-fan100.csv). [Analisi](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/badf8dc30b9f16949a406feee80fff9a21edbcd7/docs/STEP06B_FAN100_PHYSICAL_RESULTS_2026-10-25.md) | Il Sanwa risponde in ritardo rispetto a NTC; trip19.68kΩ troppo tardo per giustificare aumento dell'energia. Soglia veto **manuale 55°C** nel protocollo storico |
| **S7G** | 26 ott 2026, `HOT-251025-S7G` | Stesso massimo S6C; cutoff sperimentale `R_NTC<=40kΩ`, fan100% | **Sanwa 17°C prima ON1; 36°C prima ON3; 43°C al FAULT**. Picco POST-OFF **NON OSSERVATO**; cause/timing esatto FAULT non verificate | [S7G report/handoff](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/badf8dc30b9f16949a406feee80fff9a21edbcd7/docs/HANDOFF_2026-10-26_STEP07_S7G_TO_S7U.md). **CSV S7G non acquisito in repo. Per decisione utente non chiederne più il recupero** | Problema usabilità OLED/beep; firmware S7U pronto. Nell'ultima procedura S7G in chat era stato comunicato **veto manuale 50°C**, non confonderlo con 55°C S6C |
| **S7U nuova acquisizione** | 26 ott 2026, `HOT-261026-S7U` riferito dall'utente (firma binario non nel CSV) | Comando100%, due impulsi20s e terzo troncato19,25s dal cutoff NTC40kΩ | **Sanwa17°C iniziale/primo ON,36°C prima ON3,43°C al FAULT `NTC R LIMIT`, discesa regolare fino25°C a fermata ventola**. Aria SHT45 18,20→19,52°C OFF→20,89°C fine; NTC39,7893kΩ al cutoff, min39,5934kΩ; 717 campioni /179,021s | [Verbale completo](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/main/docs/evidence/thermal/2026-10-26-S7U-RETEST-SESSION.md), [CSV raw originale byte-identico](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/main/docs/evidence/thermal/2026-10-26-S7U-retest-raw.csv), [analisi dettagliata](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/main/docs/evidence/thermal/2026-10-26-S7U-retest-analysis.md), [protocollo precedente](https://github.com/alessandrocardelli/filament-dryer-monitor/blob/main/docs/STEP07_S7U_PHYSICAL_RETEST_PROTOCOL_2026-10-26.md) | **G1 PASS acquisizione limitata; nuovo NEXT G2/G3 review termica e safety, NO re-test** |

## Interpretation and recording

- Sanwa RD701/K reads local PLATE contact near NTC, not chamber air or the embedded bead itself. Preserve each manual ON/OFF/cooling reading and missing fields; never infer it from CSV. Full records above are authoritative for the readings.
- NTC is heater thermistor resistance. Seven old plateau pairs were obtained with both covers open and fan OFF; they are not a validated bead calibration or closed-case limit.
- SHT45 reads chamber AIR temperature/RH. PWM and heater command fields do not measure RPM, flow or current. A nominal OEM plate reference is not an approved prototype setpoint.
- Software PASS, limited physical observation and production qualification are separate. S7U/STEP08 data acquisition/replay passed within their stated scope; system safety and V1 regulation remain open.
- New tests follow AGENTS: saved WHAT/WHY/PREVIOUS/NEXT protocol and exact source/image; chronological observations, original raw data/hash, missing values, fault/events, analysis and one next decision. No repeats merely to fill already documented historical gaps.
