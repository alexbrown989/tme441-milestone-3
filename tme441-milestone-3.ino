/* TME 441 | AC-Team 9 | Milestone 3: Object manipulation
 * Camera-only approach, encoder-controlled driving, servo grip and stepper lift/flip.
 * Upload with RUN_ON_BOOT=false. Open Serial Monitor at 115200 baud.
 */
#include <Encoder.h>
#include <HUSKYLENS.h>
#include <Servo.h>
#include <Stepper.h>
#include <math.h>
#include "config.h"
#include "motor_control.h"

HUSKYLENS cam;
Servo gripper;
Stepper pivot(STEPS_PER_REV, IN1, IN3, IN2, IN4);

bool cameraReady = false;
bool missionUsed = false;
int servoAngle = 90;
long pivotPosition = 0;

// Explicit declarations keep Arduino's generated prototypes predictable.
bool initCamera();
void printCubeReading();
bool visionSettingsValid();
bool measureCube(float &gap, float &xMean);
bool approachCube();
bool gripSettingsValid();
bool pivotSettingsValid();
void moveGripper(int angle);
void jogGripper(int delta);
void testStepper();
bool flipCube();
void returnPivotEmpty();
bool driveDistance(float distanceCm);
bool rotateCCW(float angleDegrees);
void stopDriving();
void resetOdometry();
void updateOdometry();
void printPose();
void runMission();
void printMenu();

/** Initialize electronics without commanding any manipulator movement. */
void setup() {
  Serial.begin(115200);
  initMotors();
  motorHalt(LMOTOR);
  motorHalt(RMOTOR);
  resetOdometry();
  resetPID();
  pivot.setSpeed(STEPPER_RPM);
  Serial3.begin(9600);
  cameraReady = initCamera();
  printMenu();
  if (RUN_ON_BOOT) {
    delay(3000);
    runMission();
  }
}

/** Dispatch a single Serial Monitor character to a component test or mission. */
void loop() {
  if (!Serial.available()) return;
  const char cmd = Serial.read();
  switch (cmd) {
    case 'c': printCubeReading(); break;
    case 'i': cameraReady = initCamera(); break;
    case '[': if (!missionUsed) jogGripper(-2); break;
    case ']': if (!missionUsed) jogGripper(2); break;
    case 'g':
      if (!missionUsed && gripSettingsValid()) {
        moveGripper(SERVO_OPEN_DEG);
        delay(500);
        moveGripper(SERVO_CLOSED_DEG);
        delay(500);
        moveGripper(SERVO_OPEN_DEG);
      } else Serial.println(F("Grip test locked: check calibration/reset."));
      break;
    case 't': if (!missionUsed && pivotPosition == 0) testStepper(); break;
    case 'f': if (!missionUsed) flipCube(); break;
    case 'b': if (!missionUsed) returnPivotEmpty(); break;
    case 'd': if (!missionUsed) { driveDistance(-5.0f); printPose(); } break;
    case 'a':
      if (!missionUsed && pivotPosition == 0 && gripSettingsValid() && visionSettingsValid() && cameraReady) {
        moveGripper(SERVO_OPEN_DEG);
        approachCube();
      } else Serial.println(F("Approach locked: check calibration and home position."));
      break;
    case 'm': runMission(); break;
    case '?': printMenu(); break;
    default: break;
  }
}

/** Display available supervised tests. */
void printMenu() {
  Serial.println(F("M3: c=camera reading, i=reconnect camera, [ or ]=servo jog"));
  Serial.println(F("g=grip cycle, t=small stepper test, f=flip, b=return EMPTY pivot"));
  Serial.println(F("d=reverse 5cm, a=approach only, m=mission, ?=menu"));
  Serial.println(F("Home pivot manually before reset. Tests are blocking; power cutoff is the emergency stop."));
}

/** Run one full mission. On failure, stop wheels and retain any payload grip. */
void runMission() {
  if (missionUsed || pivotPosition != 0 || !cameraReady ||
      !visionSettingsValid() || !gripSettingsValid() || !pivotSettingsValid()) {
    Serial.println(F("MISSION LOCKED: verify camera, all calibrations and home position."));
    return;
  }
  missionUsed = true;
  stopDriving();
  moveGripper(SERVO_OPEN_DEG);
  if (!approachCube()) {
    stopDriving();
    Serial.println(F("ABORT: approach failed. No grip or flip attempted."));
    return;
  }
  moveGripper(SERVO_CLOSED_DEG);
  delay(500);
  // Open-loop manipulation: no force, position or payload sensor is fitted.
  if (!flipCube()) {
    stopDriving();
    Serial.println(F("ABORT: flip command rejected."));
    return;
  }
  delay(500);
  if (!driveDistance(CARRY_DISTANCE_CM)) {
    stopDriving();
    Serial.println(F("ABORT: carry movement failed. Support payload before power-off."));
    return;
  }
  stopDriving();
  printPose();
  Serial.println(F("COMMAND SEQUENCE COMPLETE: verify lift, 90deg flip, no damage and camera clearance."));
  Serial.println(F("Holding position; support payload before disconnecting power."));
}
