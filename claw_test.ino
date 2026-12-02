/* Team 9 - Milestone 3: independent claw, lift and gravity-flip test.
   Stepper closes/opens the claw. Servo pulls the string to pivot the claw.
   Serial Monitor: 115200 baud, Newline. No motion commanded at startup. */
#include <Arduino.h>
#include <Servo.h>
#include <Stepper.h>
#include <stdlib.h>
#include <ctype.h>

// ==================== WIRING (Arduino Mega 2560) ====================
// Use unused digital-capable pins (D0-D53 or A0-A15 on the Mega).
// Avoid serial pins D0/D1. Each signal must have its own pin.
const int SERVO_PIN = A8;           // Servo signal; pulls string to lift claw.
const int IN1 = A0, IN2 = A1, IN3 = A2, IN4 = A3;
// IN1=A0, IN2=A1, IN3=A2, IN4=A3: ULN2003 driver signal inputs.
// Change only if wiring changes. Servo/stepper use external regulated 5 V
// and a common ground with the Arduino.

// ==================== MOTOR SETTINGS ====================
// Pulse widths in microseconds (us): 0 and 180 degree command endpoints.
// Dr. Ford's defaults: 500 and 2500 us. These are NOT verified mechanical
// limits. If the servo binds/buzzes, stop and narrow the pulse range.
// Arduino Servo library nominal pulse range: 544-2400 us by default;
// the template intentionally extends it. Keep MIN below MAX.
const int SERVO_MIN_US = 500, SERVO_MAX_US = 2500;

// Nominal full steps per revolution of the 28BYJ-48 output shaft.
// 2048 = 360 deg; 512 = 90 deg; 128 = 22.5 deg (before external gears).
// Leave at 2048 for this motor/library unless using different hardware.
const int STEPS_PER_REV = 2048;

// Stepper speed in RPM. Serial: r15. Accepted range: 1-25 RPM.
// Start at 10; try 12-15 if reliable under load. Higher speed may stall.
int rpm = 10;

// Signed steps from fully OPEN to securely CLOSED. Serial: c128 or c-128.
// Accepted range: -2048 to +2048, excluding 0; 0 = not configured.
// Sign chooses direction; magnitude controls travel, NOT gripping force.
// Start with j16 or j32 and find the smallest reliable gripping movement.
int closeSteps = 0;

// Servo angle that lowers claw to engage the cube. Serial: d90.
// Range: 0-180 degrees; -1 = not configured. Set from physical testing.
int downAngle = -1;

// Servo angle that lifts the cube clear of the floor for transport.
// Serial: l120. Range: 0-180 degrees; -1 = not configured.
// This is the servo shaft command, NOT the claw's angle or lift height.
int liftAngle = -1;

// Servo angle that allows gravity to tip the cube onto the next face.
// Serial: f135. Range: 0-180 degrees; -1 = not configured.
// May be above or below liftAngle; depends on string winding and linkage.
int flipAngle = -1;

// Wait after a servo command so the claw can reach position and settle.
// Serial: w700. Range: 0-10000 ms. 700 ms = 0.7 s.
// This changes waiting time, NOT the servo's physical rotation speed.
unsigned long settleMs = 700;

// Observation time during the hold test before printing its completion.
// Serial: t3000. Range: 0-30000 ms. 3000 ms = 3 s.
// The cube stays lifted after this wait until p lowers/releases it.
unsigned long holdMs = 3000;

// ==================== INTERNAL STATE (do not tune) ====================
Servo svm;                         // Servo library object; attaches on first move.
Stepper stm(STEPS_PER_REV, IN1, IN3, IN2, IN4); // Coil order is intentional.
long clawSteps = 0;                // Signed commanded position relative to open.
                                    // Not measured; may drift if motor misses steps.
bool openKnown = false;            // false until z marks physical open; x clears it.
int servoAngle = -1;               // Last commanded angle (0-180); -1 = no command.
                                    // Not measured position feedback.

// All accepted ranges above describe software inputs, NOT safe mechanism
// limits. With string attached, use small angle changes (g90, g95, etc.).
// Support the cube before releasing stepper coils. Serial changes are RAM
// only; send v to record them and edit defaults above for the next power-up.

// Input: none. Return: none. Print commands and tuning instructions.
void printMenu() {
  Serial.println(F("j32 / j-32 = jog claw steps; z = mark current position OPEN"));
  Serial.println(F("g90 = servo angle; r15 = stepper RPM; c128 = set CLOSE steps"));
  Serial.println(F("d90 = set DOWN; l120 = set LIFT; f135 = set FLIP angle"));
  Serial.println(F("w700 = settle ms; t3000 = hold ms; v = view settings"));
  Serial.println(F("c = close; o = open; h = hold test; p = place/release"));
  Serial.println(F("f = flip test; x = release coils (reference lost); ? = menu"));
  Serial.println(F("Angles above are examples, not measured mechanism limits."));
}

// Input: none. Return: none. Print values for recording in the final project.
void printSettings() {
  Serial.print(F("RPM=")); Serial.println(rpm);
  Serial.print(F("CLOSE_STEPS=")); Serial.println(closeSteps);
  Serial.print(F("DOWN_ANGLE=")); Serial.println(downAngle);
  Serial.print(F("LIFT_ANGLE=")); Serial.println(liftAngle);
  Serial.print(F("FLIP_ANGLE=")); Serial.println(flipAngle);
  Serial.print(F("SETTLE_MS=")); Serial.println(settleMs);
  Serial.print(F("HOLD_MS=")); Serial.println(holdMs);
  Serial.print(F("Servo command=")); Serial.println(servoAngle);
  Serial.print(F("Claw commanded steps=")); Serial.println(clawSteps);
  Serial.print(F("Open reference known=")); Serial.println(openKnown ? F("YES") : F("NO"));
}

// Input: angle (0-180). Return: none. Direct servo movement, no speed ramp.
void moveServo(int angle) {
  if (!svm.attached()) svm.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  svm.write(angle);
  servoAngle = angle;
  Serial.print(F("Servo commanded angle: ")); Serial.println(angle);
}

// Input: signed step increment. Return: true if command accepted.
// Coils stay energized so the claw can hold its load.
bool jogClaw(long steps) {
  if (steps < -2048 || steps > 2048) {
    Serial.println(F("Use at most 2048 steps per jog; start small."));
    return false;
  }
  if (steps != 0) stm.step((int)steps);
  clawSteps += steps;
  Serial.print(F("Claw commanded position: ")); Serial.println(clawSteps);
  return true;
}

// Input: target relative to open. Return: true if movement accepted.
bool moveClawTo(long target) {
  if (!openKnown) { Serial.println(F("First open claw manually and send z.")); return false; }
  return jogClaw(target - clawSteps);
}

// Input: lift or flip angle. Return: true if sequence is configured and ready.
bool ready(int angle) {
  if (!openKnown || clawSteps != 0 || closeSteps == 0 || downAngle < 0 || angle < 0) {
    Serial.println(F("Need open reference, claw open, close steps, DOWN and LIFT/FLIP angle."));
    return false;
  }
  return true;
}

// Input: false for holding, true for gravity-assisted flip. Return: none.
void testManipulation(bool flip) {
  int angle = flip ? flipAngle : liftAngle; // Selected servo target, 0-180 or -1 unset.
  if (!ready(angle)) return;
  moveServo(downAngle); delay(settleMs);
  if (!moveClawTo(closeSteps)) return;
  moveServo(angle); delay(settleMs);
  if (flip) {
    if (!moveClawTo(0)) return; // Release at tipping position; gravity does the rest.
    delay(settleMs);
    Serial.println(F("FLIP COMMAND COMPLETE: inspect new bottom face and damage. Not verified."));
    Serial.println(F("Servo stays at flip angle; lower manually when clear."));
  } else {
    delay(holdMs);
    Serial.println(F("HOLD COMMAND COMPLETE: check clearance and slipping. Not verified."));
    Serial.println(F("Claw remains closed and lifted. Send p to lower and open."));
  }
}

// Input: command line. Return: none. A value sets a parameter; no value runs a test.
void runCommand(char *line) {
  char cmd = *line++; // First character selects the command.
  while (isspace((unsigned char)*line)) ++line;
  if (*line) {
    char *end; // Points to the first character after the parsed number.
    long n = strtol(line, &end, 10); // Signed integer; range checked per command below.
    if (end == line) { Serial.println(F("Enter an integer value.")); return; }
    while (isspace((unsigned char)*end)) ++end;
    if (*end) { Serial.println(F("Invalid number.")); return; }
    if (cmd == 'j') { jogClaw(n); return; }
    if (cmd == 'g' || cmd == 'd' || cmd == 'l' || cmd == 'f') {
      if (n < 0 || n > 180) { Serial.println(F("Servo angle must be 0-180.")); return; }
      if (cmd == 'g') { moveServo((int)n); return; }
      if (cmd == 'd') downAngle = (int)n;
      if (cmd == 'l') liftAngle = (int)n;
      if (cmd == 'f') flipAngle = (int)n;
    } else if (cmd == 'c' && n >= -2048 && n <= 2048 && n != 0) closeSteps = (int)n;
    else if (cmd == 'r' && n >= 1 && n <= 25) { rpm = (int)n; stm.setSpeed(rpm); }
    else if (cmd == 'w' && n >= 0 && n <= 10000) settleMs = n;
    else if (cmd == 't' && n >= 0 && n <= 30000) holdMs = n;
    else { Serial.println(F("Invalid setting; send ? for commands.")); return; }
    printSettings(); return;
  }
  switch (cmd) {
    case 'z': clawSteps = 0; openKnown = true; Serial.println(F("Current position marked OPEN.")); break;
    case 'c': if (closeSteps != 0) moveClawTo(closeSteps); else Serial.println(F("Set CLOSE steps first (c128 for example).")); break;
    case 'o': moveClawTo(0); break;
    case 'h': testManipulation(false); break;
    case 'f': testManipulation(true); break;
    case 'p':
      if (openKnown && downAngle >= 0) { moveServo(downAngle); delay(settleMs); moveClawTo(0); }
      else Serial.println(F("Set DOWN and open reference first."));
      break;
    case 'x':
      digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
      digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
      openKnown = false; Serial.println(F("Coils off; open reference lost.")); break;
    case 'v': printSettings(); break;
    case '?': printMenu(); break;
    default: Serial.println(F("Unknown command; send ?."));
  }
}

// Input/return: none. Initialize only; servo attaches on first movement.
void setup() {
  Serial.begin(115200);
  stm.setSpeed(rpm);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  printMenu();
}

// Input/return: none. Accept complete lines without String allocation.
void loop() {
  static char line[32]; // Command buffer: up to 31 characters plus terminator.
  static byte length = 0; // Characters stored, 0-31.
  static bool overflow = false; // True when command exceeds buffer capacity.
  while (Serial.available()) {
    char ch = Serial.read(); // Next incoming serial character.
    if (ch == '\r') continue;
    if (ch == '\n') {
      if (overflow) Serial.println(F("Command too long."));
      else if (length) { line[length] = '\0'; runCommand(line); }
      length = 0; overflow = false;
    } else if (length < sizeof(line) - 1 && !overflow) line[length++] = ch;
    else overflow = true;
  }
}
