/* Servo closes the jaws; stepper rotates a supported horizontal pivot. */

/** Check that distinct, mechanically tested open/closed servo angles are set. */
bool gripSettingsValid() {
  return GRIP_CALIBRATED && SERVO_OPEN_DEG >= 0 && SERVO_OPEN_DEG <= 180 &&
         SERVO_CLOSED_DEG >= 0 && SERVO_CLOSED_DEG <= 180 &&
         SERVO_OPEN_DEG != SERVO_CLOSED_DEG;
}

/** Check that a calibrated, representable stepper flip travel is configured. */
bool pivotSettingsValid() {
  return PIVOT_CALIBRATED && FLIP_STEPS != 0 && FLIP_STEPS >= -16000 && FLIP_STEPS <= 16000;
}

/** Move servo gradually to angle (degrees); first command initializes at that angle. */
void moveGripper(int angle) {
  angle = constrain(angle, 0, 180);
  if (!gripper.attached()) {
    gripper.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
    gripper.write(angle);
    servoAngle = angle;
    delay(500);
    return;
  }
  while (servoAngle != angle) {
    servoAngle += (angle > servoAngle) ? 1 : -1;
    gripper.write(servoAngle);
    delay(SERVO_STEP_DELAY_MS);
  }
}

/** Jog servo by delta degrees for unloaded calibration; print commanded angle. */
void jogGripper(int delta) {
  moveGripper(constrain(servoAngle + delta, 0, 180));
  Serial.print(F("Servo degrees: ")); Serial.println(servoAngle);
}

/** Test unloaded stepper with 32 steps each way; disconnect linkage first. */
void testStepper() {
  stopDriving();
  pivot.step(32);
  delay(500);
  pivot.step(-32);
  Serial.println(F("Stepper small-motion test complete."));
}

/** Rotate from manually established home to calibrated lift/flip position. */
bool flipCube() {
  if (!pivotSettingsValid() || pivotPosition != 0) {
    Serial.println(F("Flip locked: calibrate step count and home first.")); return false;
  }
  stopDriving();
  pivot.step((int)FLIP_STEPS);
  pivotPosition = FLIP_STEPS;
  // Leave coils energized. This is commanded position, not measured position.
  Serial.println(F("Flip motion commanded."));
  return true;
}

/** Return pivot to home after an EMPTY, supervised flip test only. */
void returnPivotEmpty() {
  stopDriving();
  if (pivotPosition != 0) {
    pivot.step((int)-pivotPosition);
    pivotPosition = 0;
  }
  Serial.println(F("Home motion commanded."));
}
