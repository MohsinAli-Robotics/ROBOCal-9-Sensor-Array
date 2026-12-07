#ifndef ROBOT_CONFIG_H
#define ROBOT_CONFIG_H

// ================================================================
//  ROBOT_CONFIG.H
//  All physical constants and tunable PID/speed parameters.
//  Only extern declarations here — definitions live in the .ino
// ================================================================

// ---------------- PID (web-tunable) ----------------
extern float kp;
extern float kd;
extern int   base_speed;

// ---------------- SENSOR ----------------
// Change ONLY this line to match the physical array you have wired up.
// Supported values: 3, 5, 7, 9   (add a new SENSOR_PINS case below for others)
#define SENSOR_COUNT   9

// Sensor positions used for weighted average (1..SENSOR_COUNT, centre = middle)
#define SET_POINT      ((SENSOR_COUNT + 1) / 2)

// ---------------- SENSOR PINS ----------------
// ESP32 ADC-capable GPIOs. Classic Bluetooth (used here) does NOT block
// ADC2 pins the way Wi-Fi does, so both ADC1 and ADC2 pins are safe to use.
// Rewire / edit these lists to match your actual board if different.
#if   SENSOR_COUNT == 3
  #define SENSOR_PINS { 33, 32, 34 }
#elif SENSOR_COUNT == 5
  #define SENSOR_PINS { 25, 33, 32, 35, 34 }
#elif SENSOR_COUNT == 7
  #define SENSOR_PINS { 25, 33, 32, 35, 34, 4, 13 }
#elif SENSOR_COUNT == 9
  // S1..S9 left -> right. GPIO4 removed (it is IN2 of the motor driver).
  // GPIO13/14/27/26 are ADC2: fine here because Bluetooth Classic (not Wi-Fi) is used.
  #define SENSOR_PINS { 25, 33, 32, 35, 34, 13, 14, 27, 26 }
#else
  #error "SENSOR_COUNT must be 3, 5, 7 or 9 -- add a SENSOR_PINS list for other counts in Robot_Config.h"
#endif

// ---------------- PHYSICAL GEOMETRY (mm) ----------------
// Used to calculate geometry-based lookahead timing.
//
//  Drive axle
//      |<-------- 90mm -------->| caster
//                                |<--- 50mm --->| sensor array
//
//  axle_to_sensor = 90 + 50 = 140 mm
//
#define WHEEL_DIAMETER_MM       45.0f   // rubber wheel outer diameter
#define WHEEL_CIRCUMFERENCE_MM  (WHEEL_DIAMETER_MM * 3.14159f)  // 141.4 mm
#define WHEELBASE_MM            130.0f  // left-to-right wheel centre distance
#define AXLE_TO_CASTER_MM       90.0f
#define CASTER_TO_SENSOR_MM     50.0f
#define AXLE_TO_SENSOR_MM       (AXLE_TO_CASTER_MM + CASTER_TO_SENSOR_MM) // 140 mm
// NOTE: measure this on YOUR physical board — a 7 or 9 sensor array is
// almost always physically wider than a 5-sensor array, so re-measure
// edge-sensor to edge-sensor distance whenever SENSOR_COUNT changes.
#define SENSOR_SPAN_MM          81.0f   // full width of the sensor array (mm)
#define SENSOR_PITCH_MM         (SENSOR_SPAN_MM / (SENSOR_COUNT - 1))     // 23.75 mm

// ---------------- ARRAY EMITTERS (white LEDs) ----------------
// "L" pin of the ROBOCal array (Active High -> HMT02N02S MOSFET gate).
// HIGH = all 9 white LEDs ON (~280 mA at 5 V), so keep it ON only while running.
#define EMITTER_PIN             12
// ADC input range: ADC_11db = 0-~3.1 V (Arduino default), ADC_6db = 0-~2.2 V
#define SENSOR_ADC_ATTEN        ADC_11db
// A normal line can light up to this many adjacent sensors without being a junction.
// 9-sensor array has ~15 mm pitch, so a thick line can cover 3 sensors.
#if SENSOR_COUNT >= 9
  #define LINE_MAX_BITS         3
#else
  #define LINE_MAX_BITS         2
#endif

// ---------------- MOTOR / SPEED ----------------
#define MOTOR_RPM               300     // N20 rated RPM at 7.4V
#define LOOKAHEAD_SPEED         120     // PWM (0–255) used during junction creep-forward
// Speed (mm/s) at LOOKAHEAD_SPEED PWM, assuming linear scaling from full speed
// full_speed_mm_s = (MOTOR_RPM / 60.0) * WHEEL_CIRCUMFERENCE_MM = ~708 mm/s
// lookahead fraction = LOOKAHEAD_SPEED / 255 ≈ 0.47  → ~333 mm/s
#define FULL_SPEED_MM_S         ((MOTOR_RPM / 60.0f) * WHEEL_CIRCUMFERENCE_MM)
#define LOOKAHEAD_SPEED_FRAC    (LOOKAHEAD_SPEED / 255.0f)
#define LOOKAHEAD_SPEED_MM_S    (FULL_SPEED_MM_S * LOOKAHEAD_SPEED_FRAC)
// Time (ms) to move sensor from junction centre to "ahead of junction"
#define LOOKAHEAD_MS            ((unsigned long)((AXLE_TO_SENSOR_MM / LOOKAHEAD_SPEED_MM_S) * 1000.0f))
// ≈ 395 ms — recalculated automatically if you change the constants above

// ---------------- DOTTED LINE ----------------
#define DOTTED_SEARCH_SPEED     90      // slow creep during dot gap
#define DOTTED_TIMEOUT_MS       300     // if no line found within this, treat as T/end

// ---------------- TURNING ----------------
// Time (ms) for a 90° in-place turn at TURN_SPEED PWM
// Formula: (pi * WHEELBASE_MM / 4) / speed_mm_s * 1000
// At turn speed 150 PWM → ~418 mm/s → 90° arc = (pi*130/4) mm = 102mm → ~244ms
// Tune this on your actual robot — it is the most hardware-dependent value.
#define TURN_SPEED              150
#define TURN_90_MS              260     // tune on your robot
#define TURN_45_MS              130     // half of 90°

// ---------------- PATH MEMORY ----------------
#define PATH_MEMORY_DEPTH       32      // max junctions remembered

#endif
