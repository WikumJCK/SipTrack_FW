// config.h — SINGLE source of truth for pins, thresholds, and tunables.
//
// Rules (README §4):
//   - All pin numbers and tunable thresholds live here. No magic numbers in logic.
//   - Never commit calibration constants without noting the hardware they came from.
#pragma once

#include <stdint.h>

// ===========================================================================
// Pin map (README §2). ESP32-C3 Mini.
// ===========================================================================
namespace pins {
  constexpr uint8_t WEIGHT_ADC   = 0;   // GPIO0  DF9-40 divider midpoint (ADC1_CH0)
  constexpr uint8_t BUZZER       = 1;   // GPIO1  Buzzer via NPN (LEDC PWM out)
  constexpr uint8_t DS18B20      = 2;   // GPIO2  1-Wire DQ (4.7k pull-up; strapping)
  constexpr uint8_t MPU_INT      = 3;   // GPIO3  MPU6050 INT (RTC-capable, wake)
  constexpr uint8_t TOUCH        = 4;   // GPIO4  TTP223 OUT (RTC-capable, wake)
  constexpr uint8_t HAPTIC       = 5;   // GPIO5  BC558 base — ACTIVE LOW = motor ON
  constexpr uint8_t I2C_SDA      = 6;   // GPIO6  Shared: OLED + MPU6050
  constexpr uint8_t I2C_SCL      = 7;   // GPIO7
  // GPIO8  — unconnected, strapping (must be HIGH at boot)
  // GPIO9  — unconnected, BOOT strapping pin
  constexpr uint8_t WS2812_DIN   = 10;  // GPIO10 WS2812 DIN (330R series)
  // GPIO18/19 — USB D-/D+  (never use)
  // GPIO20/21 — UART0 serial debug
}

// ===========================================================================
// I2C
// ===========================================================================
namespace i2c {
  constexpr uint32_t FREQ_HZ     = 400000;  // fast-mode; drop to 100000 if flaky
  constexpr uint8_t  ADDR_OLED   = 0x3C;
  constexpr uint8_t  ADDR_MPU    = 0x68;
}

// ===========================================================================
// OLED (SSD1306 0.91")
// ===========================================================================
namespace oled {
  constexpr uint8_t  WIDTH   = 128;
  constexpr uint8_t  HEIGHT  = 32;      // 0.91" panels are 128x32
  constexpr int8_t   RESET   = -1;      // shared reset / none
}

// ===========================================================================
// LED (WS2812 — single now; array-based for future ring, README §1)
// ===========================================================================
namespace led {
  constexpr uint8_t  COUNT       = 1;   // v2 ring: bump this, driver stays the same
  constexpr uint8_t  MAX_BRIGHT  = 64;  // moderate — shares rail w/ motor + BLE TX
  // Progress hue endpoints (FastLED HSV hue 0-255): red(0) behind → green(96) at goal.
  constexpr uint8_t  HUE_BEHIND  = 0;   // deep red/amber
  constexpr uint8_t  HUE_GOAL    = 96;  // green
  constexpr uint16_t BREATHE_MS  = 3000; // one soft breathing cycle (reminder pulse)
}

// ===========================================================================
// Haptic (vibration motor via PNP — ACTIVE LOW)
// ===========================================================================
namespace haptic {
  constexpr uint8_t  ON_LEVEL    = LOW;   // BC558 PNP: LOW = motor ON
  constexpr uint8_t  OFF_LEVEL   = HIGH;
  constexpr uint16_t PULSE_MS    = 200;
}

// ===========================================================================
// Buzzer (LEDC tone)
// ===========================================================================
namespace buzzer {
  constexpr uint8_t  LEDC_CHANNEL = 0;
  constexpr uint16_t BEEP_FREQ_HZ = 2700; // near typical passive-buzzer resonance
  constexpr uint16_t BEEP_MS      = 120;
}

// ===========================================================================
// Touch (TTP223)
// ===========================================================================
namespace touch {
  constexpr uint16_t DEBOUNCE_MS = 40;
  constexpr uint8_t  ACTIVE      = HIGH;  // TTP223 default output is active-HIGH
}

// ===========================================================================
// Sensor sampling
// ===========================================================================
namespace sampling {
  constexpr uint16_t IMU_HZ      = 50;    // Stage 3 read rate
  constexpr uint16_t LOG_HZ      = 10;    // Stage 6 CSV cadence
  constexpr uint8_t  MEDIAN_N    = 10;    // weight median window (Stage 5/6)
}

// ===========================================================================
// Weight calibration (DF9-40).  PLACEHOLDER — fill from Stage 5 measurements.
// Never trust these until measured on THIS rig; see CHANGELOG for provenance.
// ===========================================================================
namespace weight {
  constexpr float    ADC_TO_GRAM_SLOPE  = 0.0f;  // grams per raw-ADC count (TBD Stage 5)
  constexpr int32_t  ADC_TARE_OFFSET    = 0;     // raw ADC at 0 g (TBD Stage 5)
  constexpr int32_t  EXPECTED_MIN_G     = 50;    // sanity: empty bottle floor
  constexpr int32_t  EXPECTED_MAX_G     = 1200;  // sanity: full bottle ceiling
}

// ===========================================================================
// Hydration engine thresholds (Stage 7).  Tune OFFLINE against Stage 6 dataset.
// ===========================================================================
namespace hydro {
  constexpr float    DRINK_THRESHOLD_G   = 15.0f; // min drop counted as a drink
  constexpr float    REFILL_THRESHOLD_G  = 40.0f; // min gain counted as a refill
  constexpr float    SETTLE_BAND_G       = 2.0f;  // ±band for "settled" readings
  constexpr uint8_t  SETTLE_CONSEC       = 5;     // N consecutive in-band readings
  constexpr uint16_t SLOSH_SETTLE_MS     = 1800;  // 1.5–2 s slosh delay
  constexpr uint32_t REMOVED_TIMEOUT_MS  = 3600000UL; // 1 h off → require re-tare
  constexpr uint16_t DAILY_GOAL_ML       = 2000;  // default hydration goal
}

// ===========================================================================
// Reminders (Stage 8)
// ===========================================================================
namespace reminder {
  constexpr uint32_t INTERVAL_MS   = 45UL * 60UL * 1000UL; // 45 min since last drink
  constexpr uint8_t  QUIET_START_H = 22;  // no reminders 22:00–07:00
  constexpr uint8_t  QUIET_END_H   = 7;
}

// ===========================================================================
// Serial
// ===========================================================================
namespace serial {
  constexpr uint32_t BAUD = 115200;
}
