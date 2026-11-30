/* Camera-only hardware test; no ultrasonic sensor or distance calibration. */

/** Connect the UART HuskyLens and select Object Tracking mode.
 * @return True if communication and algorithm selection succeeded.
 */
bool initCamera() {
  if (!cam.begin(Serial3) || !cam.writeAlgorithm(ALGORITHM_OBJECT_TRACKING)) {
    Serial.println(F("Camera unavailable. Check UART/power and send i to retry."));
    return false;
  }
  Serial.println(F("HuskyLens connected. Learn the cube in Object Tracking mode."));
  return true;
}

/** Print raw learned-object boxes, including clipped boxes, without moving the robot. */
void printCubeReading() {
  if (!cameraReady || !cam.requestBlocks(CUBE_ID)) {
    Serial.println(F("Camera request failed. Send i to reconnect."));
    return;
  }
  // Only accept valid bounding boxes for our learned cube ID.
  int count = 0;
  while (cam.available()) {
    HUSKYLENSResult b = cam.read();
    if (b.command != COMMAND_RETURN_BLOCK || b.ID != CUBE_ID ||
        b.width <= 0 || b.height <= 0) continue;
    count++;
    // Raw pixel values: center coordinates and apparent object dimensions.
    Serial.print(F("ID=")); Serial.print(b.ID);
    Serial.print(F(" x=")); Serial.print(b.xCenter);
    Serial.print(F(" y=")); Serial.print(b.yCenter);
    Serial.print(F(" width=")); Serial.print(b.width);
    Serial.print(F(" height=")); Serial.print(b.height);
    // Flag boxes near image edges (320 x 240 image); they may be cut off.
    if (b.xCenter - b.width / 2 <= 2 || b.xCenter + b.width / 2 >= 318 ||
        b.yCenter - b.height / 2 <= 2 || b.yCenter + b.height / 2 >= 238) {
      Serial.print(F(" [possibly clipped]"));
    }
    Serial.println();
  }
  if (!count) Serial.println(F("Learned object ID 1 not visible."));
}
