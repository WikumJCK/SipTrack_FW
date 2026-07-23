// main.cpp — SipTrack staged bring-up.
//
// Stages are selected at build time via `-D STAGE=n` (see platformio.ini).
// Build/flash a stage with:   pio run -e stage0 -t upload
// Each stage is self-contained here so any stage can be re-run for debugging.
#include <Arduino.h>
#include "config.h"

#ifndef STAGE
#define STAGE 0
#endif

// ===========================================================================
// Stage 0 — Blank slate.
// Goal: confirm stable native-USB enumeration and a live serial counter.
// Done when: board stays connected for 5 minutes, serial prints a counter.
// ===========================================================================
#if STAGE == 0

static uint32_t counter = 0;

void setup() {
  Serial.begin(serial::BAUD);
  // Native USB CDC: give the host a moment to attach so early prints aren't lost.
  // Don't block forever — the device must run headless too.
  uint32_t t0 = millis();
  while (!Serial && (millis() - t0) < 2000) {
    delay(10);
  }
  Serial.println();
  Serial.println(F("SipTrack — Stage 0: blank slate"));
  Serial.println(F("If you can read this and the counter below ticks, USB is stable."));
}

void loop() {
  Serial.printf("[stage0] alive  counter=%lu  uptime=%lus\n",
                (unsigned long)counter,
                (unsigned long)(millis() / 1000));
  counter++;
  delay(1000);
}

#endif // STAGE == 0
