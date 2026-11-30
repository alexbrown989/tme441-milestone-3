/* Generic actuator controls. No gripper, pivot, lift or flip geometry assumed. */

/** Command the servo to an angle, gradually stepping if already attached.
 * @param angle Requested library angle in degrees (clamped to 0-180).
 * First attachment may cause motion; test without a linkage or payload.
 */
void moveServo(int angle) {
  angle = constrain(angle, 0, 180);
  if (!testServo.attached()) {
    // A8 is used as a digital pulse output. Attach sets the pulse limits.
    testServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
    testServo.write(angle);
    servoAngle = angle;
    delay(400);
  } else {
    // Send one-degree changes with a short delay to reduce abrupt motion.
    while (servoAngle != angle) {
      servoAngle += angle > servoAngle ? 1 : -1;
      testServo.write(servoAngle);
      delay(SERVO_STEP_DELAY_MS);
    }
  }
  Serial.print(F("Servo command (deg): ")); Serial.println(servoAngle);
}

/** Jog the servo relative to its last command.
 * @param delta Signed degrees; positive increases the command angle.
 */
void jogServo(int delta) {
  moveServo(constrain(servoAngle + delta, 0, 180));
}

/** Exercise the unloaded servo over a small range about its center. */
void testServoMotor() {
  stopDriving();
  // Start at center, move above and below center, then return to center.
  moveServo(90);
  moveServo(90 + SERVO_TEST_DEG);
  delay(400);
  moveServo(90 - SERVO_TEST_DEG);
  delay(400);
  moveServo(90);
  Serial.println(F("Servo test complete. Observe actual movement."));
}

/** Switch off all stepper coils; the shaft no longer has powered holding torque. */
void releaseStepper() {
  // ULN2003 inputs LOW de-energize the motor windings.
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

/** Jog the stepper and release its coils afterward (unloaded tests only).
 * @param steps Signed number of motor steps; negative reverses direction.
 */
void jogStepper(int steps) {
  stopDriving();
  testMotor.step(steps);
  releaseStepper();
  Serial.print(F("Stepper steps commanded: ")); Serial.println(steps);
}

/** Exercise the unloaded stepper equally in both directions. */
void testStepperMotor() {
  stopDriving();
  // Equal positive and negative step counts test both directions.
  testMotor.step(STEPPER_JOG_STEPS);
  delay(500);
  testMotor.step(-STEPPER_JOG_STEPS);
  releaseStepper();
  Serial.println(F("Stepper forward/reverse test complete. Observe actual movement."));
}
