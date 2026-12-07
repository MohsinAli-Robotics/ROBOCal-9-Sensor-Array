#ifndef JUNCTION_H
#define JUNCTION_H

// ================================================================
//  JUNCTION.H
//  1. Classifies sensor bitmask → junction type
//  2. Geometry-based lookahead: creeps forward LOOKAHEAD_MS so the
//     sensor array clears the junction, then re-reads to check for
//     a straight line ahead
//  3. Turn decision tree using path memory (backtrack logic)
//  4. Dotted-line handler: slow creep + timeout search
//
//  Sensor bitmask layout (sensor_pattern):
//    bit 0 = sensor 1 (LEFT edge)
//    bit 4 = sensor 5 (RIGHT edge)
//    e.g. 0b00100 = 0x04 = only centre sensor = normal line
//         0b11111 = 0x1F = all sensors = cross / thick junction
//         0b11100 = 0x1C = right 3 sensors = T-right or 45° right
// ================================================================

#include "Globals.h"
#include "Sensors.h"
#include "Motor_driver.h"
#include "PathMemory.h"
#include "Robot_Config.h"
#include "ManualMode.h"

// ================================================================
//  JUNCTION TYPE ENUM
// ================================================================
enum JunctionType {
  JT_NONE       = 0,  // normal line following
  JT_T_LEFT     = 1,  // T-junction, branch to left only (or left+straight)
  JT_T_RIGHT    = 2,  // T-junction, branch to right only (or right+straight)
  JT_T_BOTH     = 3,  // T-junction both sides (straight + left + right)
  JT_CROSS      = 4,  // full + cross
  JT_DIAG_45    = 5,  // 45° diagonal branch
  JT_INWARD_45  = 6,  // sharp inward 45° curve
  JT_DOTTED     = 7,  // line temporarily lost (dotted segment)
  JT_END        = 8,  // dead end / line fully lost
};

const char* junction_name(JunctionType jt) {
  switch (jt) {
    case JT_NONE:      return "NONE";
    case JT_T_LEFT:    return "T-LEFT";
    case JT_T_RIGHT:   return "T-RIGHT";
    case JT_T_BOTH:    return "T-BOTH";
    case JT_CROSS:     return "CROSS";
    case JT_DIAG_45:   return "DIAG-45";
    case JT_INWARD_45: return "INWARD-45";
    case JT_DOTTED:    return "DOTTED";
    case JT_END:       return "END";
    default:           return "?";
  }
}

// Track last known junction for web UI
JunctionType last_junction = JT_NONE;

// ================================================================
//  PATTERN CLASSIFIER
//
//  Bitmask patterns (5 bits, bit0=left sensor, bit4=right sensor):
//
//  Normal line:          0b00100  = 0x04  (centre only)
//                        0b00110  = 0x06  (centre-right pair, curving right)
//                        0b00010  = 0x02  etc — PID handles these
//
//  T-junction left:      0b11100  = 0x1C  (left 3 lit including edge)
//  T-junction right:     0b00111  = 0x07  (right 3 lit including edge)
//  T-junction both:      0b11111  = 0x1F  (all lit, or most)
//  Cross:                0b11111  = 0x1F  (all sensors)
//  45° diagonal R:       0b01110  = 0x0E  (sensors 2-3-4 wide spread)
//  Inward 45° (sharp L): 0b11000  = 0x18  (only far-left two)
//  Inward 45° (sharp R): 0b00011  = 0x03  (only far-right two)
//
//  The distinction between T-both/cross happens in the lookahead:
//  cross has a straight ahead, T-both may or may not.
// ================================================================

// ================================================================
//  Generalised for any SENSOR_COUNT (5 / 7 / 9 / ...).
//  bit 0            = leftmost sensor
//  bit (COUNT-1)    = rightmost sensor
// ================================================================
#define ALL_MASK        ((1u << SENSOR_COUNT) - 1u)
#define LEFT_EDGE_MASK   (0x01u)
#define RIGHT_EDGE_MASK  (1u << (SENSOR_COUNT - 1))
#define CENTRE_MASK      (1u << (SENSOR_COUNT / 2))
// "wide but not edge-to-edge" = every middle sensor lit, both edges off
#define DIAG45_MASK      (ALL_MASK & ~LEFT_EDGE_MASK & ~RIGHT_EDGE_MASK)
// "sharp inward" = only the two leftmost, or only the two rightmost, sensors lit
#define INWARD_L_MASK    (0x03u)
#define INWARD_R_MASK    (0x03u << (SENSOR_COUNT - 2))

// Returns true if the pattern looks like a junction (not just normal PID line)
bool is_junction_pattern(uint8_t pat) {
  int bits = __builtin_popcount(pat);
  // 1 or 2 adjacent sensors = normal line, PID handles it
  if (bits <= LINE_MAX_BITS) return false;
  // more sensors than a normal line can cover = junction candidate
  return true;
}

// NOTE: with SENSOR_COUNT == 3, there simply aren't enough sensors to tell
// a left T-junction from a right one -- only a full "all sensors lit"
// crossing is reliably detectable. That's a physical sensor-count
// limitation, not a bug; use 5+ sensors for real junction navigation.
JunctionType classify_junction(uint8_t pat) {
  int bits = __builtin_popcount(pat);

  // No sensors = line lost
  if (bits == 0) return JT_END;

  // 1..LINE_MAX_BITS sensors = normal line, PID handles
  if (bits <= LINE_MAX_BITS) return JT_NONE;

  // All sensors lit = cross or thick T-both
  if (pat == ALL_MASK) return JT_CROSS;

  bool left_edge  = (pat & LEFT_EDGE_MASK);
  bool right_edge = (pat & RIGHT_EDGE_MASK);
  bool centre     = (pat & CENTRE_MASK);

  // T-junction: both outer edges lit
  if (left_edge && right_edge) return JT_T_BOTH;

  // T-junction left branch: left edge on, right edge off
  if (left_edge && !right_edge && bits >= 3) return JT_T_LEFT;

  // T-junction right branch: right edge on, left edge off
  if (right_edge && !left_edge && bits >= 3) return JT_T_RIGHT;

  // 45° diagonal: every middle sensor lit, edges off
  if (pat == DIAG45_MASK) return JT_DIAG_45;

  // Inward 45° sharp: only the far-left or far-right pair
  if (pat == INWARD_L_MASK || pat == INWARD_R_MASK) return JT_INWARD_45;

  // Wide centre cluster: treat as diagonal
  if (bits == LINE_MAX_BITS + 1 && centre) return JT_DIAG_45;

  // Fallback for any other 3+ pattern: treat as T
  return (left_edge) ? JT_T_LEFT : JT_T_RIGHT;
}

// ================================================================
//  LOOKAHEAD CHECK
//  Creeps forward exactly LOOKAHEAD_MS (geometry-derived) so the
//  sensor array moves from the junction to the point directly ahead.
//  Returns true if a line is detected ahead (straight option exists).
// ================================================================
bool lookahead_check() {
  // Creep forward at LOOKAHEAD_SPEED for the calculated time
  motor(LOOKAHEAD_SPEED, LOOKAHEAD_SPEED);
  delay(LOOKAHEAD_MS);
  motor(0, 0);
  delay(30);  // brief settle before reading

  Sensor_reading();

  // "Straight line ahead" = centre 1-3 sensors lit, no edge sensors
  // i.e. pattern looks like a normal line, not another junction
  int bits = __builtin_popcount(sensor_pattern);
  bool edge_lit = (sensor_pattern & LEFT_EDGE_MASK) || (sensor_pattern & RIGHT_EDGE_MASK);
  return (bits >= 1 && bits <= LINE_MAX_BITS && !edge_lit);
}

// ================================================================
//  DOTTED LINE HANDLER
//  Robot has lost the line (total == 0). Slow-creep and search.
//  Returns true if line found again, false if timeout (treat as end).
// ================================================================
bool handle_dotted_line() {
  Serial.println("Dotted: searching...");
  unsigned long start = millis();

  while (millis() - start < DOTTED_TIMEOUT_MS) {
    motor(DOTTED_SEARCH_SPEED, DOTTED_SEARCH_SPEED);
    delay(20);
    motor(0, 0);
    Sensor_reading();
    if (total > 0) {
      Serial.println("Dotted: line found");
      return true;
    }
  }

  Serial.println("Dotted: timeout");
  return false;
}

// ================================================================
//  JUNCTION HANDLER — main entry point
//
//  Called from loop() when classify_junction() returns non-NONE.
//  Steps:
//    1. Log the junction type
//    2. Creep forward LOOKAHEAD_MS (geometry-based)
//    3. Check if straight line exists ahead
//    4. Decide turn direction using path memory (backtrack logic)
//    5. Execute the turn
//    6. Record the decision in path memory
// ================================================================
void handle_junction(JunctionType jt) {
  last_junction = jt;
  Serial.print("Junction: ");
  Serial.println(junction_name(jt));

  // ── DOTTED LINE ──
  if (jt == JT_DOTTED || jt == JT_END) {
    bool found = handle_dotted_line();
    if (!found) {
      // Treat as dead end — U-turn and backtrack
      Serial.println("Dead end: U-turn");
      turn_uturn();
      path_push('U');
      path_save();
    }
    return;
  }

  // ── GEOMETRY LOOKAHEAD ──
  bool straight_ahead = lookahead_check();
  Serial.print("Straight ahead: ");
  Serial.println(straight_ahead ? "YES" : "NO");

  // ── TURN DECISION ──
  char decision = '\0';

  if (manual_mode) {
    // MANUAL MODE: follow the turn sequence programmed from the app
    // instead of deciding automatically. See ManualMode.h.
    decision = manual_next_turn();
    if (decision == '\0') {
      // Queue exhausted — stop and wait rather than guess
      Serial.println("Manual path exhausted — stopping");
      bt_println("MANUAL DONE");
      robot_running = false;
      motor(0, 0);
      last_junction = jt;
      return;
    }
  } else if (straight_ahead) {
    // Always prefer straight: least disruption to path
    decision = 'S';
  } else {
    // No straight: choose based on junction type and history
    switch (jt) {
      case JT_T_LEFT:
        decision = 'L';
        break;
      case JT_T_RIGHT:
        decision = 'R';
        break;
      case JT_T_BOTH:
      case JT_CROSS:
        // No straight found: try left first (convention)
        decision = 'L';
        break;
      case JT_DIAG_45:
        // Diagonal branch: follow it (acts like a left or right curve)
        // Determine direction from which edge was lit before lookahead
        decision = (last_junction == JT_T_LEFT) ? 'L' : 'R';
        break;
      case JT_INWARD_45:
        // Sharp inward: follow the dominant side
        decision = (sensor_pattern & INWARD_L_MASK) ? 'L' : 'R';
        break;
      default:
        decision = 'S';
    }
  }

  // ── EXECUTE TURN ──
  switch (decision) {
    case 'S':
      // Already crept forward, just resume PID
      Serial.println("Decision: STRAIGHT");
      break;
    case 'L':
      Serial.println("Decision: LEFT");
      turn_left_90();
      break;
    case 'R':
      Serial.println("Decision: RIGHT");
      turn_right_90();
      break;
    case 'U':
      Serial.println("Decision: U-TURN");
      turn_uturn();
      break;
  }

  // ── RECORD IN PATH MEMORY ──
  path_push(decision);
  path_save();
}

// ================================================================
//  FULL JUNCTION PIPELINE — call from loop()
//  Returns true if a junction was handled (skip PID this cycle).
// ================================================================
bool junction_pipeline() {
  Sensor_reading();

  // Line fully lost — only trigger dotted handler after confirmed gap
  // is_dotted_gap() ignores absences shorter than DOTTED_CONFIRM_MS
  if (total == 0) {
    if (is_dotted_gap()) {
      handle_junction(JT_DOTTED);
      return true;
    }
    return false;  // gap too short — noise, keep going
  }

  JunctionType jt = classify_junction(sensor_pattern);
  if (jt == JT_NONE) return false;  // normal line, let PID handle

  handle_junction(jt);
  return true;
}

#endif