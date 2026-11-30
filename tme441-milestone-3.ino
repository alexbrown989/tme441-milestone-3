/* TME 441 | AC-Team 9 | Milestone 3 hardware test platform
 * Independent supervised tests; no autonomous motion or mechanism assumptions.
 * Arduino Mega 2560. Serial Monitor: 115200 baud, one command at a time.
 */
#include <Encoder.h>
#include <HUSKYLENS.h>
#include <Servo.h>
#include <Stepper.h>
#include <math.h>
#include "config.h"
#include "motor_control.h"

// Library objects shared by the supporting .ino files.
HUSKYLENS cam;
Servo testServo;
// Arduino Stepper library needs the IN1, IN3, IN2, IN4 coil order.
// Physical wires still go from D22-D25 to IN1-IN4 in numerical order.
Stepper testMotor(STEPS_PER_REV, IN1, IN3, IN2, IN4);
bool cameraReady = false;
int servoAngle = 90; // Last commanded angle, not a measured position.

// Function declarations let the main sketch call the supporting files.

bool initCamera();
void printCubeReading();
void moveServo(int angle);
void jogServo(int delta);
void testServoMotor();
void releaseStepper();
void jogStepper(int steps);
void testStepperMotor();
bool driveDistance(float distanceCm);
bool rotateCCW(float angleDegrees);
void stopDriving();
void resetOdometry();
void updateOdometry();
void printPose();
void testDrive(float distanceCm);
void testTurn(float degrees);
void printMenu();

/** Set up electronics; do not move the wheels, servo or stepper at startup. */
void setup() {
  Serial.begin(115200); // USB Serial Monitor.

  // Initialize the existing M2 motor drivers and keep the wheels stopped.
  initMotors();
  motorHalt(LMOTOR);
  motorHalt(RMOTOR);
  // Treat the starting chassis position and heading as the odometry origin.
  resetOdometry();
  resetPID();
  // Prepare stepper speed, but leave its coils off. Servo attaches on command only.
  testMotor.setSpeed(STEPPER_RPM);
  releaseStepper();
  // Camera communication uses the existing Mega Serial3 wiring.
  Serial3.begin(9600);
  cameraReady = initCamera();
  printMenu();
}

/** Run one independent hardware test for each received command. */
void loop() {
  if (!Serial.available()) return;
  const char cmd = Serial.read();
  // Each character runs exactly one independent test. No automatic mission.
  switch (cmd) {
    case 't': testStepperMotor(); break;
    case '+': jogStepper(STEPPER_JOG_STEPS); break;
    case '-': jogStepper(-STEPPER_JOG_STEPS); break;
    case 'x': releaseStepper(); Serial.println(F("Stepper coils released.")); break;
    case 's': testServoMotor(); break;
    case '[': jogServo(-SERVO_JOG_DEG); break;
    case ']': jogServo(SERVO_JOG_DEG); break;
    case 'n': moveServo(90); break;
    case 'c': printCubeReading(); break;
    case 'i': cameraReady = initCamera(); break;
    case 'w': testDrive(DRIVE_TEST_CM); break;
    case 'd': testDrive(-DRIVE_TEST_CM); break;
    case 'l': testTurn(TURN_TEST_DEG); break;
    case 'r': testTurn(-TURN_TEST_DEG); break;
    case 'p': printPose(); break;
    case '?': printMenu(); break;
    case '\r': case '\n': break;
    default: Serial.println(F("Unknown command. Enter ? for menu.")); break;
  }
  // Ignore queued characters rather than unexpectedly starting another test.
  while (Serial.available()) Serial.read();
}

/** Print the available tests and remind the operator about safety. */
void printMenu() {
  Serial.println(F("\n=== MILESTONE 3 HARDWARE TESTS ==="));
  Serial.println(F("t: stepper forward/reverse; + or -: stepper jog; x: release coils"));
  Serial.println(F("Servo signal: A8 (digital output)."));
  Serial.println(F("s: small servo sweep; [ or ]: servo jog; n: servo center"));
  Serial.println(F("c: camera readings; i: reconnect camera"));
  Serial.println(F("w: drive forward; d: drive backward; l/r: turn left/right"));
  Serial.println(F("p: print odometry; ?: menu"));
  Serial.println(F("No calibration flags. No autonomous mission."));
  Serial.println(F("Test actuators unloaded. Tests block; physical power cutoff is the emergency stop."));
}
