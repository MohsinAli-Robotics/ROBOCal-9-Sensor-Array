#ifndef GLOBALS_H
#define GLOBALS_H

// ================================================================
//  GLOBALS.H
//  extern declarations for every variable that is shared across
//  multiple header files.  The actual definitions live in the .ino.
// ================================================================

#include <Preferences.h>
#include "Robot_Config.h"

// Defined in the .ino, used by Junction.h
void bt_println(const String &s);

// ---------------- SHARED OBJECTS ----------------
extern Preferences preferences;

// ---------------- ROBOT STATE ----------------
extern bool robot_running;

// ---------------- SENSOR DATA ----------------
// Calibration arrays — defined in Calibration.h, used everywhere
extern int sensor_min[SENSOR_COUNT];
extern int sensor_max[SENSOR_COUNT];
extern int threshold[SENSOR_COUNT];

// Live sensor output
extern int  s[SENSOR_COUNT];        // 1 = on line, 0 = off line
extern int  sensor_position;        // weighted sum
extern int  total;                  // how many sensors see line
extern float avg;                   // weighted average position (1.0–5.0)
extern uint8_t sensor_pattern;      // bitmask s[4]..s[0], bit0=sensor1

// ---------------- COLOUR MODE ----------------
extern bool inverted;               // true = white line on black background

// ---------------- PID ----------------
extern float kp;
extern float kd;
extern int   base_speed;

#endif
