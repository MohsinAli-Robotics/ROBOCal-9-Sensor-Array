#ifndef SENSORS_H
#define SENSORS_H

// ================================================================
//  SENSORS.H
//
//  NEW in this version:
//  1. Live colour auto-switching while robot is running.
//     Every COLOUR_CHECK_INTERVAL ms, check background level.
//     If majority of sensors consistently read opposite polarity
//     for COLOUR_CONFIRM_COUNT consecutive checks → switch mode.
//     This handles crossing from white-bg half to black-bg half.
//
//  2. Dotted line detection while running.
//     If total == 0 for more than DOTTED_CONFIRM_MS, flag as dotted.
//     Short gap (< DOTTED_CONFIRM_MS) is ignored — just noise.
//     Junction.h handles the actual dotted-line search behaviour.
//
//  TCRT5000 on this board:
//    Black surface → LOW  analog value
//    White surface → HIGH analog value
//    Normal mode   (black line, white bg): on-line = value < threshold
//    Inverted mode (white line, black bg): on-line = value > threshold
// ================================================================

#include "Globals.h"

// ---------------- SENSOR PINS ----------------
// Pulled from the SENSOR_PINS macro in Robot_Config.h (depends on SENSOR_COUNT)
const int sensor_pins[SENSOR_COUNT] = SENSOR_PINS;

// Weighting positions 1..SENSOR_COUNT, filled at boot by sensors_setup()
int position[SENSOR_COUNT];

void sensors_setup() {
  for (int i = 0; i < SENSOR_COUNT; i++) position[i] = i + 1;
  analogReadResolution(12);
  analogSetAttenuation(SENSOR_ADC_ATTEN);
  pinMode(EMITTER_PIN, OUTPUT);
  digitalWrite(EMITTER_PIN, HIGH);        // white LED emitters ON
}

// ================================================================
//  COLOUR DETECTION TUNING
// ================================================================

// How often (ms) to sample background for colour-switch check
#define COLOUR_CHECK_INTERVAL   80

// How many consecutive checks must agree before switching mode.
// Prevents false switches on thin lines / noise.
// At 80ms interval, 4 checks = 320ms of consistent reading before switch.
#define COLOUR_CONFIRM_COUNT    4

// Minimum sensors that must agree for a colour decision (out of 5)
#define COLOUR_MAJORITY         ((SENSOR_COUNT / 2) + 1)

// Dotted gap: if line is absent for longer than this, treat as dotted
#define DOTTED_CONFIRM_MS       60

// ================================================================
//  INTERNAL STATE (not exposed externally)
// ================================================================
static unsigned long last_colour_check   = 0;
static int           colour_confirm_ctr  = 0;  // + = trending inverted, - = trending normal
static unsigned long line_lost_since     = 0;
static bool          line_currently_lost = false;

// ================================================================
//  ONE-SHOT COLOUR DETECTION
//  Called after calibration. Takes 10 averaged readings and decides
//  initial mode based on which polarity the background sits on.
// ================================================================
void detect_colour_mode() {
  long sum[SENSOR_COUNT] = {0};
  for (int r = 0; r < 10; r++) {
    for (int i = 0; i < SENSOR_COUNT; i++) sum[i] += analogRead(sensor_pins[i]);
    delay(5);
  }

  int high_count = 0;
  for (int i = 0; i < SENSOR_COUNT; i++) {
    if ((sum[i] / 10.0f) > threshold[i]) high_count++;
  }

  // Majority high → bright background → normal (black line on white)
  // Majority low  → dark  background → inverted (white line on black)
  inverted = (high_count < COLOUR_MAJORITY);

  Serial.print("Initial colour mode: ");
  Serial.println(inverted ? "INVERTED (white line / black bg)" : "NORMAL (black line / white bg)");
}

// ================================================================
//  LIVE COLOUR AUTO-SWITCH
//  Called inside Sensor_reading() every COLOUR_CHECK_INTERVAL ms.
//
//  Logic:
//  - Read raw ADC values for all sensors
//  - Count how many are ABOVE threshold (high = bright = white bg)
//  - Count how many are BELOW threshold (low  = dark  = black bg)
//  - If background majority flips and holds for COLOUR_CONFIRM_COUNT
//    consecutive checks → toggle inverted flag
//
//  Key insight: when the robot is ON the line, 1–2 sensors read the
//  line colour and the rest read the background. So majority (3–4 out
//  of 5) always reflects the background, not the line.
// ================================================================
void check_colour_live(int raw[]) {
  if (millis() - last_colour_check < COLOUR_CHECK_INTERVAL) return;
  last_colour_check = millis();

  int high_count = 0;
  for (int i = 0; i < SENSOR_COUNT; i++) {
    if (raw[i] > threshold[i]) high_count++;
  }
  int low_count = SENSOR_COUNT - high_count;

  // high_count >= COLOUR_MAJORITY → bright background → should be normal mode
  // low_count  >= COLOUR_MAJORITY → dark  background → should be inverted mode
  bool should_be_inverted = (low_count >= COLOUR_MAJORITY);

  if (should_be_inverted != inverted) {
    // Trending toward a switch — increment counter
    colour_confirm_ctr++;
    if (colour_confirm_ctr >= COLOUR_CONFIRM_COUNT) {
      inverted = should_be_inverted;
      colour_confirm_ctr = 0;
      Serial.print("Colour switched → ");
      Serial.println(inverted ? "INVERTED" : "NORMAL");
    }
  } else {
    // Reading consistent with current mode — reset counter
    colour_confirm_ctr = 0;
  }
}

// ================================================================
//  DOTTED LINE TRACKER
//  Returns true if the line has been absent long enough to be a dot gap.
//  Short absences (sensor noise, brief lift) are ignored.
// ================================================================
bool check_dotted(int current_total) {
  if (current_total > 0) {
    // Line present — reset lost tracker
    line_lost_since     = 0;
    line_currently_lost = false;
    return false;
  }

  // Line absent
  if (!line_currently_lost) {
    line_currently_lost = true;
    line_lost_since     = millis();
    return false;  // just started losing it — wait before acting
  }

  // Has been lost for a while — is it long enough to be dotted?
  return (millis() - line_lost_since >= DOTTED_CONFIRM_MS);
}

// ================================================================
//  SENSOR READING — main function called every loop
//  Populates: s[], sensor_pattern, sensor_position, total, avg
//  Also runs: live colour check, dotted line tracker
// ================================================================
void Sensor_reading() {
  sensor_position = 0;
  total           = 0;
  sensor_pattern  = 0;

  // Read raw ADC values first (needed for colour check)
  int raw[SENSOR_COUNT];
  for (int i = 0; i < SENSOR_COUNT; i++) raw[i] = analogRead(sensor_pins[i]);

  // Live colour auto-switch check (runs every COLOUR_CHECK_INTERVAL ms)
  check_colour_live(raw);

  // Classify each sensor as on-line or off-line
  for (int i = 0; i < SENSOR_COUNT; i++) {
    if (!inverted) {
      s[i] = (raw[i] < threshold[i]) ? 1 : 0;  // black line: low = on line
    } else {
      s[i] = (raw[i] > threshold[i]) ? 1 : 0;  // white line: high = on line
    }

    if (s[i]) sensor_pattern |= (1 << i);
    sensor_position += s[i] * position[i];
    total           += s[i];
  }

  // Weighted average position (1.0–5.0), neutral if line lost
  if (total > 0) {
    avg = (float)sensor_position / total;
  } else {
    avg = SET_POINT;
  }
}

// ================================================================
//  IS_DOTTED — call from junction_pipeline() in Junction.h
//  Wraps the dotted tracker using the already-computed total.
// ================================================================
bool is_dotted_gap() {
  return check_dotted(total);
}

#endif