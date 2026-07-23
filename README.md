# SipTrack — Smart Hydration Tracker (NexivoLabs)

Firmware for a smart bottle attachment that estimates water consumption, shows daily
progress on an ambient LED gauge, reminds intelligently, and syncs to a phone over BLE.

**Current phase:** v0.1 breadboard prototype — sensor validation and staged bring-up.
**Target MCU:** ESP32-C3 Mini (native USB, BLE 5.0)

---

## 1. Product context (read this before writing code)

This is not a notification gadget. Two product principles drive firmware decisions:

1. **The LED is an ambient status light, not a blinker.** With a single WS2812, progress
   is expressed through *colour*, not fill: a slow hue transition through the day — deep
   red/amber when behind the goal, shifting through yellow and green as it's approached.
   Reminders are a soft breathing pulse, never a blink. Ambient visible progress drives
   habit; blinking reminders get the device unplugged.
   *(A multi-LED ring giving a true fill arc is a v2 upgrade once sensing is proven —
   keep the LED driver code array-based so adding LEDs is a constant change, not a rewrite.)*
2. **The device must work standalone.** If the phone app is never opened again, the LED
   gauge, reminders and local logging must all still work. BLE is a sync layer, not a
   dependency.

A third principle drives the architecture:

3. **Data before algorithms.** We collect a labeled sensor dataset against a manual
   drink diary *before* writing classification logic, then tune thresholds by replaying
   recordings offline. Never tune live.

---

## 2. Hardware

### Bill of materials (v0.1 prototype)

| Component | Part | Role |
|---|---|---|
| MCU | ESP32-C3 Mini | Main controller, BLE, native USB |
| IMU | MPU6050 (6-axis) | Pickup / tilt / drink-event detection, I2C 0x68 |
| Weight sensor | DF9-40 (FSR) | **Experimental** — under validation |
| Temperature | DS18B20 | Bottle surface temp, 1-Wire |
| Display | 0.91" OLED SSD1306 | Stats readout, I2C 0x3C |
| LED | WS2812 (×1, single) | Ambient hydration status via colour |
| Haptic | Vibration motor + BC558 (PNP) | Silent reminders |
| Audio | Buzzer + NPN driver | Escalation alert (likely cut before PCB) |
| Input | TTP223 | Touch button (C3 has no native cap-touch) |

### Pinmap

| GPIO | Connects to | Type | Notes |
|---|---|---|---|
| GPIO0 | DF9-40 divider midpoint | Analog in | ADC1_CH0 — ADC2 unusable while radio active |
| GPIO1 | Buzzer (via NPN) | PWM out | LEDC channel |
| GPIO2 | DS18B20 DQ | 1-Wire | Strapping pin; 4.7k pull-up satisfies boot-HIGH |
| GPIO3 | MPU6050 INT | Digital in | RTC-capable → wake on motion |
| GPIO4 | TTP223 OUT | Digital in | RTC-capable → wake on touch |
| GPIO5 | BC558 base (1k series) | Digital out | **ACTIVE LOW = motor ON** |
| GPIO6 | I2C SDA | I2C | Shared: OLED + MPU6050 |
| GPIO7 | I2C SCL | I2C | |
| GPIO8 | *unconnected* | — | Strapping, must be HIGH at boot |
| GPIO9 | *unconnected* | — | BOOT strapping pin |
| GPIO10 | WS2812 DIN (330Ω series) | Digital out | |
| GPIO18/19 | *reserved* | — | USB D− / D+ — never use |
| GPIO20/21 | *reserved* | — | UART0 serial debug |

### Electrical gotchas that affect firmware

- **BC558 is PNP → drive GPIO5 LOW to turn the motor ON.** Getting this backwards
  leaves the motor running constantly and browning out the board.
- **WS2812 runs at 3.3V** (at 5V the data threshold is marginal). A single LED draws up
  to ~60 mA at full white, which is manageable on USB — but keep brightness moderate
  anyway, since the vibration motor and BLE TX spikes share the same rail.
- **ADC on the C3 is non-linear near the rails.** Calibrate the DF9-40 divider and keep
  readings mid-range.
- **BLE TX draws ~350 mA spikes.** Expect brownouts if peripherals are active
  simultaneously on a weak USB port.

---

## 3. Development environment

- **PlatformIO** (VS Code), framework: `arduino`, platform: `espressif32`, board: `esp32-c3-devkitm-1`
- Serial monitor at **115200**
- Native USB CDC: set `-D ARDUINO_USB_CDC_ON_BOOT=1` and `-D ARDUINO_USB_MODE=1` in build flags

### Known issue: USB connect/disconnect loop

The C3 uses native USB, so the USB device only exists while firmware runs. A crashing
sketch causes endless re-enumeration. **Recovery:** hold BOOT (GPIO9), plug in, release.
Then:

```
esptool.py --chip esp32c3 erase_flash
```

Do this before the first upload of this project.

### Libraries

- `Adafruit MPU6050` + `Adafruit Unified Sensor`
- `Adafruit SSD1306` + `Adafruit GFX`
- `FastLED` or `Adafruit NeoPixel`
- `OneWire` + `DallasTemperature`
- `NimBLE-Arduino` (much smaller footprint than the stock BLE stack — use this)

---

## 4. Firmware architecture

Layer separation is deliberate: a future MCU swap (nRF52840 if ESP32 power draw kills
battery life) must not require rewriting application logic.

```
src/
  main.cpp              — setup/loop, task creation
  config.h              — pin definitions, thresholds, tunables (SINGLE source of truth)
  drivers/              — thin hardware wrappers, no business logic
    imu.cpp/.h          — MPU6050 init, read, motion interrupt config
    weight.cpp/.h       — DF9-40 ADC read + median filter (swappable for NAU7802)
    temp.cpp/.h         — DS18B20
    display.cpp/.h      — SSD1306 rendering
    leds.cpp/.h         — WS2812 patterns (progress hue, breathing pulse, charging)
                          write against an LED array (size 1 now) for future ring support
    haptic.cpp/.h       — motor pulses (remember: active LOW)
    buzzer.cpp/.h       — LEDC tones
    touch.cpp/.h        — TTP223 debounced input
  sensing/
    sensor_manager.cpp  — sampling schedule, filtering, settled-reading detection
  logic/
    hydration_engine.cpp— the drink-detection state machine
    reminder.cpp        — smart reminder scheduling
  io/
    datalog.cpp         — CSV logging over serial (Stage 6) + NVS daily totals
    ble_service.cpp     — NimBLE GATT
  power/
    power_manager.cpp   — deep sleep, wake sources, battery state
```

**Rules:**
- All pin numbers and tunable thresholds live in `config.h`. No magic numbers in logic.
- Drivers never call into logic. Logic never touches GPIO directly.
- The hydration engine takes sensor readings as function arguments and returns events —
  keep it pure so it can be unit-tested by replaying recorded CSV data.

---

## 5. Staged bring-up plan

**Build one stage at a time. Verify, commit, then move on.** Wiring everything and
flashing a full application makes a single fault take hours to isolate.

Each stage is a separate PlatformIO environment or a `#define STAGE n` switch so any
stage can be re-run for debugging.

### Stage 0 — Blank slate
Erase flash, flash a blink/serial-print sketch. Confirm stable USB enumeration.
**Done when:** board stays connected for 5 minutes, serial prints a counter.

### Stage 1 — I2C scan
Scan the bus on GPIO6/7.
**Done when:** scanner reports exactly 0x3C (OLED) and 0x68 (MPU6050).

### Stage 2 — OLED
Init SSD1306, render text and a progress bar primitive.
**Done when:** display shows a test pattern and a moving bar.

### Stage 3 — MPU6050
Read accel/gyro at 50 Hz, print to serial. Compute pitch angle from accelerometer.
**Done when:** tilting the board prints a sane pitch angle 0–90°.

### Stage 4 — Outputs (LED / haptic / buzzer / touch)
- WS2812 (single): solid colour test, then a hue sweep red→green and a slow breathing
  pulse, at moderate brightness (≤64). Write the driver against an LED *array* of size 1
  so expanding to a ring later is a one-line change.
- Vibration motor: 200 ms pulse — **confirm LOW = on**
- Buzzer: short beep via LEDC
- TTP223: debounced press detection triggering an LED change

**Done when:** touch press triggers a haptic pulse and an LED change.

### Stage 5 — DS18B20 + DF9-40
Temperature read; DF9-40 raw ADC print with a median filter over 10 samples.
Place known weights (100 g / 200 g / 500 g) and record raw values.
**Done when:** a calibration table exists mapping raw ADC to grams, and repeatability
over 30 minutes is documented.

### Stage 6 — Data logger (THE CRITICAL STAGE)
Stream timestamped CSV over serial at 10 Hz:

```
millis,weight_raw,weight_g,ax,ay,az,gx,gy,gz,pitch,temp_c,touch
```

Capture to a file on the PC (`pio device monitor > session.csv`). Use the rig with a
real bottle for several days while keeping a manual diary of actual events
(drank ~100 ml @ 09:14, refill @ 11:02, knocked over @ 14:30).

**Done when:** several days of labeled data exist. This dataset becomes the permanent
regression test suite — everything downstream depends on it.

### Stage 7 — Hydration engine
Implement the state machine below. Write an offline replay harness (a desktop C++ or
Python script) that feeds recorded CSV through the same logic and reports hits, misses
and false positives against the diary.

**Done when:** ≥90% of real drink events detected with <1 false positive per day on the
recorded dataset.

### Stage 8 — UX + BLE
LED hue mapped to daily-total progress; smart reminders; NimBLE GATT exposing drink events,
daily total, battery. Verify with nRF Connect before any app work.

### Stage 9 — Power
Deep sleep with wake on MPU6050 INT (GPIO3) and touch (GPIO4). Measure sleep and active
current. Produce a battery-life estimate.

---

## 6. Drink detection state machine (Stage 7 spec)

```
IDLE           bottle present, weight stable
               → slow re-tare permitted HERE ONLY
   ↓ weight drops toward tare
LIFTED         save last stable weight, start event timer
   ↓ weight returns
SETTLING       wait for settled reading:
                 - median filter over ~10 samples
                 - N consecutive readings within ±2 g
                 - 1.5–2 s slosh settle delay
   ↓
CLASSIFY       new < old − DRINK_THRESHOLD  → DRINK  (log old−new ml)
               new > old + REFILL_THRESHOLD → REFILL (reset baseline)
               otherwise                    → MOVED  (log nothing)
   ↓
IDLE
```

### Edge cases to handle explicitly

| Case | Approach |
|---|---|
| Slow sensor drift | Re-tare gradually, **only** while IDLE, never mid-event |
| Condensation on cold bottle | Slow weight gain over minutes — discriminate from refill by rate of change |
| Off-centre placement | Rigid platform over the sensor; document supported bottle range |
| Wrong object placed on sensor | Sanity-check against an expected bottle weight range |
| Bottle removed for hours | Timeout → require re-tare on return |

### IMU path (portable variant / v2)

Pitch > ~45° sustained > 1 s with low angular jitter = drink posture (drinking is smooth
and held; carrying and washing are erratic). Hand-tuned thresholds first — expect ~80%
accuracy. Only reach for an Edge Impulse classifier if thresholds demonstrably fail;
thresholds are debuggable, models are not.

---

## 7. Open decision gates

| Gate | Decision | Trigger |
|---|---|---|
| **Weight sensor** | Keep DF9-40 only if error ≤ ±25 ml and drift is manageable, else switch to load cell + NAU7802 | End of Stage 5 |
| **Buzzer** | Likely cut before PCB — audible alerts on a desk device drive unplugging | End of Stage 8 |
| **MCU** | nRF52840 if ESP32-C3 sleep current can't hit multi-week battery life | End of Stage 9 |

The NAU7802 fallback is I2C, so it drops onto the existing GPIO6/7 bus with **zero pin
reassignment** — which is exactly why the weight-sensor gate stays cheap to execute.

---

## 8. Conventions

- Commit after every passing stage, message format: `stage3: MPU6050 pitch reading working`
- Tag prototype revisions: `proto-v0.1`, `proto-v0.2`
- Keep a `CHANGELOG.md`; every significant decision gets 3 lines with the *rationale*
- Never commit calibration constants without noting the hardware they were measured on

---

## 9. Instructions for Claude Code

Start at **Stage 0** and work upward. Do not skip ahead to the hydration engine — the
state machine cannot be tuned without the Stage 6 dataset, and building it early means
tuning against guesses.

For each stage:
1. Implement only that stage's scope
2. Build and confirm it compiles for `esp32-c3-devkitm-1`
3. Tell me what to observe on the hardware to verify it
4. Wait for my confirmation before continuing

Set up `platformio.ini`, `config.h`, and the directory skeleton from section 4 first,
then begin Stage 0. Prefer small, readable modules over clever abstractions — this is a
prototype whose main job is producing trustworthy sensor data.