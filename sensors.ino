/* HuskyLens-only ranging. Uses the bounding box of the learned cube, not a tag. */

/** Connect to the existing UART camera and select object tracking. Returns success. */
bool initCamera() {
  if (!cam.begin(Serial3) || !cam.writeAlgorithm(ALGORITHM_OBJECT_TRACKING)) {
    Serial.println(F("ERROR: HuskyLens connection or algorithm selection failed."));
    return false;
  }
  Serial.println(F("HuskyLens ready. Learn cube as ID 1 in Object Tracking mode."));
  return true;
}

/** Read one valid cube box. Outputs x center and height in pixels. */
bool readCubeBox(int &x, int &height, int &y, int &width) {
  if (!cameraReady || !cam.requestBlocks(CUBE_ID)) return false;
  int count = 0;
  while (cam.available()) {
    HUSKYLENSResult b = cam.read();
    if (b.command != COMMAND_RETURN_BLOCK || b.ID != CUBE_ID ||
        b.height <= 0 || b.width <= 0) continue;
    // A clipped bounding box no longer measures the entire cube face.
    if (b.xCenter - b.width / 2 <= 2 || b.xCenter + b.width / 2 >= 318 ||
        b.yCenter - b.height / 2 <= 2 || b.yCenter + b.height / 2 >= 238) continue;
    x = b.xCenter; height = b.height; y = b.yCenter; width = b.width;
    count++;
  }
  return count == 1;
}

/** Check measured calibration and gripping geometry before allowing travel. */
bool visionSettingsValid() {
  return VISION_CALIBRATED && CAL_GAP_FAR_CM > CAL_GAP_NEAR_CM &&
         CAL_GAP_NEAR_CM >= 0.0f && CAL_HEIGHT_FAR_PX > 0.0f &&
         CAL_HEIGHT_NEAR_PX > CAL_HEIGHT_FAR_PX && GRIP_GAP_CM >= 0.0f &&
         GRIP_GAP_CM < 5.0f &&
         (!ENABLE_ENCODER_HANDOFF || (HANDOFF_GAP_CM >= CAL_GAP_NEAR_CM &&
          HANDOFF_GAP_CM <= CAL_GAP_FAR_CM && HANDOFF_GAP_CM > GRIP_GAP_CM &&
          HANDOFF_GAP_CM - GRIP_GAP_CM <= MAX_HANDOFF_CM));
}

/** Convert a measured cube-box height (px) to chassis-to-cube gap (cm). */
float gapFromHeight(float h) {
  const float a = (CAL_GAP_FAR_CM - CAL_GAP_NEAR_CM) /
                  (1.0f / CAL_HEIGHT_FAR_PX - 1.0f / CAL_HEIGHT_NEAR_PX);
  const float b = CAL_GAP_FAR_CM - a / CAL_HEIGHT_FAR_PX;
  return a / h + b;
}

/** Print raw box coordinates, optionally with calibrated gap, without movement. */
void printCubeReading() {
  int x, h, y, w;
  if (!readCubeBox(x, h, y, w)) {
    Serial.println(F("No unique complete learned cube box.")); return;
  }
  Serial.print(F("x=")); Serial.print(x);
  Serial.print(F(" y=")); Serial.print(y);
  Serial.print(F(" width=")); Serial.print(w);
  Serial.print(F(" height=")); Serial.print(h);
  if (visionSettingsValid()) {
    Serial.print(F(" gap_cm=")); Serial.print(gapFromHeight(h), 2);
  }
  Serial.println();
}

/** Get three stationary cube observations; return mean height-based gap and x. */
bool measureCube(float &gap, float &xMean) {
  if (!visionSettingsValid()) return false;
  float gaps[3];
  long xSum = 0;
  for (int i = 0; i < 3; i++) {
    int x, h, y, w;
    if (!readCubeBox(x, h, y, w)) return false;
    gaps[i] = gapFromHeight(h);
    if (!isfinite(gaps[i]) || gaps[i] < CAL_GAP_NEAR_CM - GAP_TOLERANCE_CM ||
        gaps[i] > CAL_GAP_FAR_CM + GAP_TOLERANCE_CM ||
        fabsf(x - CAMERA_CENTER_X) > MAX_X_ERROR_PX) return false;
    xSum += x;
    delay(100);
  }
  float lo = min(gaps[0], min(gaps[1], gaps[2]));
  float hi = max(gaps[0], max(gaps[1], gaps[2]));
  if (hi - lo > 2.0f) return false;
  gap = (gaps[0] + gaps[1] + gaps[2]) / 3.0f;
  xMean = xSum / 3.0f;
  return true;
}
