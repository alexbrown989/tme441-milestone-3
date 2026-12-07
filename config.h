/* TME 441 | AC-Team 9 | Adjust the robot here. */
#ifndef M3_CONFIG_H
#define M3_CONFIG_H
#include <Arduino.h>

// 1. HARDWARE PINS (Arduino Mega 2560)
const uint8_t IN1 = A0, IN2 = A1, IN3 = A2, IN4 = A3;
const uint8_t SERVO_PIN = A8;
const uint8_t SONAR_TRIG = 22, SONAR_ECHO = 23; // HC-SR04; confirm wiring.

// 2. MANIPULATION: change these first.
const int CLOSE_STEPS = -2048; // Negative CLOSES on our robot; positive opens.
const bool CLAW_STARTS_OPEN = true; // Match physical claw at power-on; false if known closed.
const int STEPPER_RPM = 15;   // Claw speed; start at 10-15 RPM. Reduce if it stalls.
const int SERVO_LIFT = 180;   // Pivot lift / gravity-flip angle, 0-180 degrees.
const int SERVO_DOWN = 0;     // Lowered pivot reference, 0-180 degrees; verify.
const unsigned long SERVO_SETTLE_MS = 1000; // Wait for pivot, NOT servo speed.
const float CARRY_DISTANCE_CM = 15.0f; // Drive back and forward with cube lifted.

// Derived motor settings: normally leave these alone.
const int STEPS_PER_REV = 2048; // Nominal motor output shaft steps/revolution.
const int OPEN_STEPS = -CLOSE_STEPS; // Automatically reverse the closing travel.
const int SERVO_MIN_US = 500, SERVO_MAX_US = 2500; // Dr. Ford's example pulse limits.
const unsigned long FLIP_SETTLE_MS = 1000; // Wait for cube to settle after release.

// 3. ULTRASONIC CUBE APPROACH (no camera calibration required).
// All depth measurements are from the ultrasonic sensor FACE to the cube FACE.
const float GRIP_DEPTH_CM = 20.0f; // Initial estimate from 20 cm claw length. Measure actual grip depth.
const float STAGING_DEPTH_CM = 30.0f; // Clearance for sideways alignment turns.
// Positive means claw is LEFT of sonar. Assumes sonar is in line with camera.
const float CLAW_LEFT_OFFSET_CM = 5.5f; // Measured camera-to-claw; assumes sonar aligns with camera.
const float SONAR_OFFSET_CM = 0.0f; // Add measured ruler minus reported distance.
const float STAGING_TOL_CM = 1.0f; // Distance tolerance for staging / direct approach.
const float MAX_APPROACH_STEP_CM = 25.0f; // Remeasure after each bounded drive.
const float MAX_APPROACH_TRAVEL_CM = 85.0f; // Total stage travel safety bound.
const bool ALLOW_INITIAL_RETREAT = true; // Clear rear path required for near starts.
const long DRIVE_SPEED_TICKS = 1100L; // Normal M2 speed limit (encoder ticks/sec).

// Optional cube-camera diagnostics ONLY. Not used by ultrasonic approach.
const int CUBE_ID = 1;
const float CUBE_RANGE_SCALE = 2289.048f; // Approximate cube range; not mission-critical.

// 4. MANUAL DRIVE TESTS
const float DRIVE_TEST_CM = 5.0f;
const float TURN_TEST_DEG = 15.0f;

// 5. MILESTONE 2 / FUTURE MILESTONE 4: existing measured calibration
const float WHEEL_DIAMETER_CM = 8.0f;
const float TRACK_WIDTH_CM = 17.85f;
const float ENCODER_TICKS_PER_WHEEL_REV = 1632.67f;
const float CAMERA_CENTER_X = 165.5f;
const float CAMERA_FOCAL_PIXELS = 300.4f;
const float RANGE_SCALE = 3360.0f; // AprilTags ONLY; do not use for the cube.
const float RANGE_OFFSET_CM = 0.0f;
const float CAMERA_YAW_OFFSET_DEG = 0.0f;
const float CAMERA_TO_FRONT_CM = 0.0f;
const bool ENABLE_LEGACY_MOTION = true; // Only explicit tag commands move the robot.
const int VERIFY_TAG_ID = 1;
const float ACTUAL_DISTANCE_CM = -1.0f; // Optional ruler reference; negative disables.
const float ACTUAL_ANGLE_DEG = 999.0f;  // Optional angle reference; 999 disables.
#endif
