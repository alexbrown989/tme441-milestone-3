/* Straight approach because the specification places the cube directly ahead. */

/** Approach the learned cube in bounded encoder increments. Returns success. */
bool approachCube() {
  float travel = 0.0f;
  for (int attempt = 0; attempt < 40; attempt++) {
    stopDriving();
    float gap, x;
    if (!measureCube(gap, x)) {
      Serial.println(F("ABORT: cube missing, clipped, off-center or range not validated."));
      return false;
    }
    float remaining = gap - GRIP_GAP_CM;
    Serial.print(F("gap_cm=")); Serial.print(gap, 2);
    Serial.print(F(" x=")); Serial.println(x, 1);
    if (remaining < -GAP_TOLERANCE_CM) {
      Serial.println(F("ABORT: cube too close to capture position.")); return false;
    }
    if (remaining <= GAP_TOLERANCE_CM) return true;
    // Optional, bounded last move from a valid measurement. Never guess after loss.
    if (ENABLE_ENCODER_HANDOFF && gap <= HANDOFF_GAP_CM &&
        remaining <= MAX_HANDOFF_CM) {
      if (travel + remaining > MAX_TRAVEL_CM) return false;
      return driveDistance(remaining);
    }
    float step = min(remaining, remaining > 10.0f ? MAX_APPROACH_STEP_CM : NEAR_APPROACH_STEP_CM);
    if (travel + step > MAX_TRAVEL_CM || !driveDistance(step)) return false;
    travel += step;
    delay(180);
  }
  stopDriving();
  Serial.println(F("ABORT: approach iteration limit."));
  return false;
}
