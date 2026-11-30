/* Adapted from Team 9 M2 driving.ino: same wheel geometry and encoder control,
 * but reduced speed and shorter timeouts for the cardboard payload.
 */
const long MAX_SPEED_TICKS = 450L;
const long MIN_SPEED_TICKS = 180L;
const long ACCEL_STEP_TICKS = 30L;
const long RAMP_DOWN_TICKS = 300L;
const unsigned long MOVEMENT_TIMEOUT_MS = 15000UL;
const unsigned long NO_PROGRESS_TIMEOUT_MS = 2500UL;

/** Brake both wheels and update dead reckoning. */
void stopDriving() {
  motorHalt(LMOTOR); motorHalt(RMOTOR);
  updateOdometry(); resetPID();
}

/** Return a ramped wheel speed for remaining encoder ticks. */
long profiledSpeed(long remaining, long accelSpeed) {
  if (remaining <= 0) return 0;
  const long decelSpeed = remaining >= RAMP_DOWN_TICKS ? MAX_SPEED_TICKS :
    MIN_SPEED_TICKS + (MAX_SPEED_TICKS - MIN_SPEED_TICKS) * remaining / RAMP_DOWN_TICKS;
  return min(accelSpeed, decelSpeed);
}

/** Move wheels by signed distances (cm); false on stall or timeout. */
bool moveWheels(float leftCm, float rightCm) {
  stopDriving();
  const float ticksPerCm = ENCODER_TICKS_PER_WHEEL_REV / (PI * WHEEL_DIAMETER_CM);
  const long targetL = lroundf(fabsf(leftCm) * ticksPerCm);
  const long targetR = lroundf(fabsf(rightCm) * ticksPerCm);
  const int dirL = leftCm < 0 ? -1 : 1, dirR = rightCm < 0 ? -1 : 1;
  const long startL = enc_l.read(), startR = enc_r.read();
  const unsigned long start = millis();
  unsigned long progressTimeL = start, progressTimeR = start;
  long bestL = 0, bestR = 0, accel = MIN_SPEED_TICKS;
  bool doneL = targetL == 0, doneR = targetR == 0;
  resetPID();
  while (!doneL || !doneR) {
    updateOdometry();
    const unsigned long now = millis();
    const long progressL = dirL * (enc_l.read() - startL);
    const long progressR = dirR * (enc_r.read() - startR);
    if (progressL > bestL) { bestL = progressL; progressTimeL = now; }
    if (progressR > bestR) { bestR = progressR; progressTimeR = now; }
    doneL = doneL || progressL >= targetL;
    doneR = doneR || progressR >= targetR;
    if (doneL && doneR) break;
    if (now - start >= MOVEMENT_TIMEOUT_MS ||
        (!doneL && now - progressTimeL >= NO_PROGRESS_TIMEOUT_MS) ||
        (!doneR && now - progressTimeR >= NO_PROGRESS_TIMEOUT_MS)) {
      stopDriving(); Serial.println(F("ERROR: wheel timeout or encoder stall.")); return false;
    }
    accel = min(accel + ACCEL_STEP_TICKS, MAX_SPEED_TICKS);
    const long speedL = doneL ? 0 : dirL * profiledSpeed(targetL - progressL, accel);
    const long speedR = doneR ? 0 : dirR * profiledSpeed(targetR - progressR, accel);
    updatePID(speedL, speedR, false);
    if (doneL) motorHalt(LMOTOR);
    if (doneR) motorHalt(RMOTOR);
    delay(PID_INT);
  }
  stopDriving(); delay(200); updateOdometry(); resetPID();
  return true;
}

/** Drive straight by signed distance (cm); returns movement success. */
bool driveDistance(float distanceCm) { return moveWheels(distanceCm, distanceCm); }

/** Rotate about chassis center by signed degrees; positive is CCW. */
bool rotateCCW(float angleDegrees) {
  const float arc = PI * TRACK_WIDTH_CM * angleDegrees / 360.0f;
  return moveWheels(-arc, arc);
}
