#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H

// ================================================================
//  MOTOR_DRIVER.H
//  L298N on ESP32 — Arduino core 2.x compatible.
//
//  FIX: Left/right were swapped. Motor assignment is now:
//    Left  motor = IN1/IN2 + ENA (CH_ENA, channel 0)
//    Right motor = IN3/IN4 + ENB (CH_ENB, channel 1)
//
//  If robot still goes opposite after this fix, swap the two
//  physical motor wires on your L298N (OUT1↔OUT2 or OUT3↔OUT4).
// ================================================================

#include "Robot_Config.h"

// ---------------- PIN DEFINITIONS ----------------
#define IN1  2
#define IN2  4
#define IN3  19
#define IN4  18
#define ENA   22
#define ENB   23

#define CH_ENA  0   // Left  motor PWM channel
#define CH_ENB  1   // Right motor PWM channel

// ---------------- SETUP ----------------
void motor_setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(ENA, 5000, 8);
  ledcAttach(ENB, 5000, 8);
#else
  ledcSetup(CH_ENA, 5000, 8);
  ledcSetup(CH_ENB, 5000, 8);
  ledcAttachPin(ENA, CH_ENA);
  ledcAttachPin(ENB, CH_ENB);
#endif
}

// ================================================================
//  CORE DRIVE
//  left  > 0 = left  wheel forward
//  right > 0 = right wheel forward
//
//  Left  motor = IN1/IN2 + ENA
//  Right motor = IN3/IN4 + ENB
// ================================================================
void motor(int left, int right) {

  // Left motor (IN1/IN2 + ENA)
  if (left >= 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else {
    left = -left;
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  }

  // Right motor (IN3/IN4 + ENB)
  if (right >= 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else {
    right = -right;
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  }

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(ENB, constrain(left,  0, 255));
  ledcWrite(ENA, constrain(right, 0, 255));
#else
  ledcWrite(CH_ENB, constrain(left,  0, 255));
  ledcWrite(CH_ENA, constrain(right, 0, 255));
#endif
}

// ---------------- TURN HELPERS ----------------
void turn_left_90() {
  motor(-TURN_SPEED, TURN_SPEED);
  delay(TURN_90_MS);
  motor(0, 0);
}

void turn_right_90() {
  motor(TURN_SPEED, -TURN_SPEED);
  delay(TURN_90_MS);
  motor(0, 0);
}

void turn_left_45() {
  motor(-TURN_SPEED, TURN_SPEED);
  delay(TURN_45_MS);
  motor(0, 0);
}

void turn_right_45() {
  motor(TURN_SPEED, -TURN_SPEED);
  delay(TURN_45_MS);
  motor(0, 0);
}

void turn_uturn() {
  motor(TURN_SPEED, -TURN_SPEED);
  delay(TURN_90_MS * 2);
  motor(0, 0);
}

void creep_forward(unsigned long ms) {
  motor(LOOKAHEAD_SPEED, LOOKAHEAD_SPEED);
  delay(ms);
  motor(0, 0);
}

void creep_slow(unsigned long ms) {
  motor(DOTTED_SEARCH_SPEED, DOTTED_SEARCH_SPEED);
  delay(ms);
  motor(0, 0);
}

#endif