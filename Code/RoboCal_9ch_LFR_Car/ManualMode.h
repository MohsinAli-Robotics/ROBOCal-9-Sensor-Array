#ifndef MANUAL_MODE_H
#define MANUAL_MODE_H

// ================================================================
//  MANUAL_MODE.H
//
//  Two independent features live here:
//
//  1. MANUAL TURN SEQUENCE ("LFR Calibration & Testing" > Manual mode)
//     The app pre-programs a sequence of turns (S/L/R/U) with SETPATH.
//     While manual_mode == true, handle_junction() (Junction.h) pulls
//     the next turn from this queue at every junction instead of
//     deciding automatically. AUTO mode is unchanged (existing
//     lookahead + priority logic).
//
//  2. LIVE RC DRIVE ("Bluetooth Car" button)
//     The app sends DRIVE l=<pwm> r=<pwm> continuously while a
//     joystick/arrow button is held. A watchdog stops the motors if
//     no DRIVE command arrives within DRIVE_TIMEOUT_MS, so the car
//     always fails safe on a dropped Bluetooth connection.
// ================================================================

#include "Globals.h"
#include "Robot_Config.h"
#include "Motor_driver.h"

// ---------------- MANUAL TURN QUEUE ----------------
bool manual_mode = false;                     // false = AUTO, true = MANUAL
char manual_queue[PATH_MEMORY_DEPTH];
int  manual_queue_len = 0;
int  manual_queue_idx = 0;

// Load a new turn sequence, e.g. "LSRS" (Left, Straight, Right, Straight)
// Valid characters: S L R U (anything else is ignored)
void manual_set_path(const String &seq) {
  manual_queue_len = 0;
  manual_queue_idx = 0;
  for (int i = 0; i < (int)seq.length() && manual_queue_len < PATH_MEMORY_DEPTH; i++) {
    char c = toupper(seq[i]);
    if (c == 'S' || c == 'L' || c == 'R' || c == 'U') {
      manual_queue[manual_queue_len++] = c;
    }
  }
}

void manual_clear_path() {
  manual_queue_len = 0;
  manual_queue_idx = 0;
}

// Returns the next queued turn, or '\0' if the queue is exhausted
char manual_next_turn() {
  if (manual_queue_idx >= manual_queue_len) return '\0';
  return manual_queue[manual_queue_idx++];
}

String manual_path_to_string() {
  String out = "";
  for (int i = 0; i < manual_queue_len; i++) {
    if (i == manual_queue_idx) out += "|";   // marks current position
    out += manual_queue[i];
  }
  if (manual_queue_idx == manual_queue_len) out += "|";
  return out;
}

// ---------------- LIVE RC DRIVE ----------------
#define DRIVE_TIMEOUT_MS   400     // fail-safe: stop if no DRIVE cmd within this window

bool          drive_active   = false;
unsigned long last_drive_ms  = 0;

// Called from cmd_drive() (in the .ino) whenever a DRIVE command arrives
void manual_drive(int left_pwm, int right_pwm) {
  left_pwm  = constrain(left_pwm,  -255, 255);
  right_pwm = constrain(right_pwm, -255, 255);
  motor(left_pwm, right_pwm);
  drive_active  = true;
  last_drive_ms = millis();
}

// Call this every loop() iteration. Stops the motors if the phone stops
// sending DRIVE commands (app closed, out of range, etc).
void manual_drive_watchdog() {
  if (drive_active && (millis() - last_drive_ms > DRIVE_TIMEOUT_MS)) {
    motor(0, 0);
    drive_active = false;
  }
}

#endif
