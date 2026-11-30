/* TME 441 - Team 9 - Milestone 3 hardware settings.
 * Change pin assignments and test increments here, not in individual functions.
 * No mechanism geometry or camera distance calibration is required.
 */
#ifndef M3_CONFIG_H
#define M3_CONFIG_H
#include <Arduino.h>

// New actuator wiring (Arduino Mega 2560).
// ULN2003 inputs are numbered in physical wiring order.
const uint8_t IN1 = 22;
const uint8_t IN2 = 23;
const uint8_t IN3 = 24;
const uint8_t IN4 = 25;
// A8 is analog-capable but is used as a DIGITAL servo signal (D62 on Mega).
// Servo red -> external regulated 5 V; brown/black -> common ground.
const uint8_t SERVO_PIN = A8;

// Stepper hardware test settings; not mechanism calibration.
const int STEPS_PER_REV = 2048;  // Nominal output shaft full steps per revolution.
const int STEPPER_RPM = 5;        // Slow unloaded test speed, rev/min.
const int STEPPER_JOG_STEPS = 32; // Steps per jog command, about 5.6 degrees nominal.

// Servo hardware test settings. Pulse limits are conservative starting values.
// Commanded angles are not measurements of the physical shaft angle.
const int SERVO_MIN_US = 1000;
const int SERVO_MAX_US = 2000;
const int SERVO_JOG_DEG = 5;       // Degrees per manual jog.
const int SERVO_TEST_DEG = 15;    // Sweep +/-15 degrees about the center.
const unsigned long SERVO_STEP_DELAY_MS = 35; // Delay between 1-degree commands.

// HuskyLens learned cube ID; no conversion from pixels to distance yet.
const int CUBE_ID = 1;

// Short independent drive tests (signed commands selected in the main sketch).
const float DRIVE_TEST_CM = 5.0f;
const float TURN_TEST_DEG = 15.0f;

// Existing Team 9 wheel calibration from Milestone 2; unchanged.
const float WHEEL_DIAMETER_CM = 8.0f;
const float TRACK_WIDTH_CM = 17.85f;
const float ENCODER_TICKS_PER_WHEEL_REV = 1632.67f;
#endif
