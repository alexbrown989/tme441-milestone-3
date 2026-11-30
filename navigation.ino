/* Manual encoder-controlled movement tests. Future autonomous navigation belongs here. */

/** Test straight driving with the existing encoder controller.
 * @param distanceCm Signed travel in cm; positive forward, negative reverse.
 */
void testDrive(float distanceCm) {
  bool ok = driveDistance(distanceCm);
  Serial.println(ok ? F("Drive command completed.") : F("Drive test failed."));
  printPose();
}

/** Test an in-place turn and report the estimated pose.
 * @param degrees Signed turn in degrees; positive counterclockwise.
 */
void testTurn(float degrees) {
  bool ok = rotateCCW(degrees);
  Serial.println(ok ? F("Turn command completed.") : F("Turn test failed."));
  printPose();
}
