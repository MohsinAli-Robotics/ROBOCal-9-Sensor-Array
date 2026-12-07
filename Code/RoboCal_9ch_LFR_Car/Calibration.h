#ifndef CALIBRATION_H
#define CALIBRATION_H

// ================================================================
//  CALIBRATION.H
//  - Sweeps robot to find sensor min/max
//  - Calls detect_colour_mode() after sweep
//  - Saves/loads all calibration + colour flag + base_speed to NVS
//  - PID_LINE_FOLLOW() with clamped output and avg fallback
//
//  Bug fixes applied:
//    #2  avg holds SET_POINT when total==0 (in Sensors.h)
//    #5  PID output clamped before passing to motor()
//    #6  calibrate_sensors() sends server response (in .ino)
// ================================================================

#include "Globals.h"
#include "Robot_Config.h"
#include "Sensors.h"
#include "Motor_driver.h"

// ================================================================
//  SAVE
// ================================================================
void save_calibration() {
  preferences.begin("LFR", false);
  for (int i = 0; i < SENSOR_COUNT; i++) {
    preferences.putInt(("t"   + String(i)).c_str(), threshold[i]);
    preferences.putInt(("min" + String(i)).c_str(), sensor_min[i]);
    preferences.putInt(("max" + String(i)).c_str(), sensor_max[i]);
  }
  preferences.putInt("speed",    base_speed);
  preferences.putBool("inv",     inverted);
  preferences.end();
  Serial.println("Calibration saved");
}

// ================================================================
//  LOAD
// ================================================================
void load_calibration() {
  preferences.begin("LFR", true);
  for (int i = 0; i < SENSOR_COUNT; i++) {
    threshold[i]  = preferences.getInt(("t"   + String(i)).c_str(), 2000);
    sensor_min[i] = preferences.getInt(("min" + String(i)).c_str(), 0);
    sensor_max[i] = preferences.getInt(("max" + String(i)).c_str(), 4095);
  }
  base_speed = preferences.getInt("speed",  180);
  inverted   = preferences.getBool("inv",   false);
  preferences.end();
  Serial.print("Calibration loaded. Inverted=");
  Serial.println(inverted);
}

// ================================================================
//  CALIBRATE
//  Robot sweeps left-right 120 ticks × 15ms = 1800ms.
//  Then detects colour mode from the final sensor state.
//  Note: the web server handler wraps this and calls server.send()
//  AFTER this function returns (see .ino handle_calibrate).
// ================================================================
void calibrate_sensors() {
  // Reset min/max
  for (int i = 0; i < SENSOR_COUNT; i++) {
    sensor_min[i] = 4095;
    sensor_max[i] = 0;
  }

  // Sweep: first 60 ticks left, next 60 ticks right
  for (int t = 0; t < 120; t++) {
    if (t < 60) motor(120, -120);
    else        motor(-120, 120);

    for (int i = 0; i < SENSOR_COUNT; i++) {
      int v = analogRead(sensor_pins[i]);
      sensor_min[i] = min(sensor_min[i], v);
      sensor_max[i] = max(sensor_max[i], v);
    }
    delay(15);
  }

  motor(0, 0);

  // Compute thresholds as midpoints
  for (int i = 0; i < SENSOR_COUNT; i++) {
    threshold[i] = (sensor_min[i] + sensor_max[i]) / 2;
  }

  // Auto-detect colour mode from current sensor readings
  detect_colour_mode();

  save_calibration();
}

// ================================================================
//  PID LINE FOLLOW
//  Uses clamped output — bug fix #5.
//  avg is already protected against total==0 in Sensor_reading().
// ================================================================
float prev_error = 0;

void PID_LINE_FOLLOW() {
  Sensor_reading();

  float error = SET_POINT - avg;  // positive = robot drifted right, steer left
  float P     = kp * error;
  float D     = kd * (error - prev_error);
  float pid   = P + D;
  prev_error  = error;

  // Clamp PID output so it never exceeds full motor range
  pid = constrain(pid, -(float)base_speed, (float)base_speed);

  int left_speed  = constrain((int)(base_speed + pid), -255, 255);
  int right_speed = constrain((int)(base_speed - pid), -255, 255);

  motor(left_speed, right_speed);
}

#endif
