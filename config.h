#ifndef M3_CONFIG_H
#define M3_CONFIG_H
#include <Arduino.h>

// Arduino Mega 2560: new pins, separate from M2 drive/encoder/UART pins.
const uint8_t IN1 = 22, IN2 = 23, IN3 = 24, IN4 = 25;
const uint8_t SERVO_PIN = 26;
const int STEPS_PER_REV = 2048; // Nominal output shaft, full stepping.
const int STEPPER_RPM = 5;
const long FLIP_STEPS = 512; // EXAMPLE: direct drive, positive direction. Measure actual gearing.
const bool PIVOT_CALIBRATED = false;
const int SERVO_OPEN_DEG = 90; // Placeholder: set from unloaded tests.
const int SERVO_CLOSED_DEG = 90; // Placeholder: set for gentle cardboard grip.
const bool GRIP_CALIBRATED = false;
const int SERVO_MIN_US = 1000, SERVO_MAX_US = 2000;
const unsigned long SERVO_STEP_DELAY_MS = 35;

// HuskyLens object tracking, ID 1. Measure gap from a fixed chassis datum
// to the near cube face; use the SAME datum for the desired gripping gap.
const int CUBE_ID = 1;
const float CAMERA_CENTER_X = 165.5f; // M2 value; verify for the gripper.
const float MAX_X_ERROR_PX = 25.0f;
const float CAL_GAP_FAR_CM = 50.0f;
const float CAL_GAP_NEAR_CM = 3.0f;
const float CAL_HEIGHT_FAR_PX = 0.0f; // Enter measured value.
const float CAL_HEIGHT_NEAR_PX = 0.0f; // Enter measured value.
const float GRIP_GAP_CM = 0.0f; // Measure actual capture position.
const bool VISION_CALIBRATED = false;
const float GAP_TOLERANCE_CM = 1.0f;
const float MAX_APPROACH_STEP_CM = 5.0f;
const float NEAR_APPROACH_STEP_CM = 1.5f;
const float MAX_TRAVEL_CM = 55.0f;
const float CARRY_DISTANCE_CM = -15.0f;
// Optional final encoder-only approach: OFF until measured and validated.
const bool ENABLE_ENCODER_HANDOFF = false;
const float HANDOFF_GAP_CM = 0.0f;
const float MAX_HANDOFF_CM = 5.0f;
const bool RUN_ON_BOOT = false; // Keep false until all tests pass.
const float WHEEL_DIAMETER_CM = 8.0f;
const float TRACK_WIDTH_CM = 17.85f;
const float ENCODER_TICKS_PER_WHEEL_REV = 1632.67f;
#endif
