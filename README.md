TME 441 Milestone 3 — AC-Team 9
Team: AC-Team 9
Members: [Enter all team members and GitHub usernames before submission.]
Solution
The Arduino Mega uses a HuskyLens camera in object tracking mode to locate the 3-inch cube and estimate the gap from bounding-box height. Encoder-feedback driving adapted from Milestone 2 approaches in bounded increments. A servo closes the gripper, a geared stepper rotates a horizontal pivot to lift and flip the cube 90 degrees, and the robot reverses 15 cm while holding it. This is a proposed mechanism and software architecture, not a verified physical result. There is no ultrasonic sensor or AprilTag requirement.
Files and installation
Copy the entire tme441-milestone-3 sketch folder into the root of your fork. Remove the original test-only sketch if it is also in the repo root, so there is exactly one active sketch. Open tme441-milestone-3/tme441-milestone-3.ino in Arduino IDE. Select Arduino Mega or Mega 2560 / ATmega2560. Install Encoder, Servo, Stepper and HUSKYLENS (the same HUSKYLENS library as M2). Upload and open Serial Monitor at 115200 baud. No automatic movement occurs at boot unless explicitly enabled in config.h.
- config.h: all new pins, camera geometry/calibration, actuator and mission settings.
- tme441-milestone-3.ino: setup, Serial test menu, mission coordination.
- sensors.ino: cube tracking and camera gap estimation.
- navigation.ino: approach logic with bounded encoder movements and fail-stop behavior.
- manipulation.ino: slow servo movement and stepper lift/flip.
- motor_control.h, driving.ino, odometry.ino: adapted Team 9 M2 motor PID, driving and dead reckoning. Speed reduced to 450 ticks/s; PID integral bounded; shorter stall/timeout limits. Retest before loading the cube.
Wiring (Mega 2560)
Keep all existing M2 drive wiring: right motor direction D8/D7, PWM D9; left direction D11/D12, PWM D10; right encoder D18/D2; left encoder D3/D19; camera UART Serial3 (camera TX to Mega RX3 D15; camera RX to Mega TX3 D14). Use the original camera power wiring if suitable. New connections:
Device	Mega / external supply
ULN2003 IN1, IN2, IN3, IN4	D22, D23, D24, D25 respectively
ULN2003 power + / -	External regulated 5 V / common GND
Servo signal	D26
Servo red / brown or black	External regulated 5 V / common GND
Stepper motor	ULN2003 keyed connector
Mega GND	External supply GND


Do not connect the external regulated motor rail to the Arduino 5 V output. Verify L7805CV input voltage, heat dissipation, and current capability under combined loads, including holding and servo peak current. Do not power from a rectangular 9 V battery unless its current capability is validated. Keep an accessible power cutoff and support the payload before cutting actuator power. A single standard Servo instance on the Mega normally uses Timer5, leaving D9/D10 PWM available; verify wheel response after attaching it.
Calibration and test sequence
1. With power off, place the pivot in the mechanically defined low capture/home position. No limit switch or position feedback is assumed. Disconnect the servo horn/linkage and stepper load before first tests; support moving assemblies. Turn on power and open Serial Monitor. Commands are single characters (newline ignored).
2. Send t: unloaded stepper jog of 32 steps in each direction. Confirm coil order and direction. Test the regulator under load; monitor for heat and resets.
3. Send [ and ] to jog servo in 2-degree increments. Verify actual angles and safe travel. Install the horn at a known position; measure open and gentle closed commands with padded, compliant jaws. Set SERVO_OPEN_DEG, SERVO_CLOSED_DEG and GRIP_CALIBRATED=true only after testing. The 1000–2000 us pulse range is a conservative initial range, not a guarantee of travel. g tests open/close/open, supervised.
4. Determine FLIP_STEPS from actual gear ratio and measured 90-degree horizontal rotation. 512 steps is nominal for direct drive (2048/rev), not a measured setting. Confirm direction and clearance with empty mechanism, then set PIVOT_CALIBRATED=true. Send f for one lift/flip; send b to return only when empty and the return path is safe. Avoid forced end stops. Manually restore true home before each reset. No feedback detects missed steps.
5. Lift the chassis wheels for initial d test (reverse 5 cm command); then test on floor with clear path. Confirm encoders increase in expected direction; retest under dummy load.
6. Set HuskyLens to Object Tracking, UART 9600, learn the actual cube as ID 1. Tracking a plain cardboard cube may fail; verify it can keep the whole near face in the bounding box at every starting distance. Mount camera above/back from the gripper if needed, with clear view at capture and carry. If allowed, a visible removable target on a face can help tracking, but do not assume permission. Do not use old AprilTag scale constants.
7. Use a fixed datum on the robot front, measure the gap to near cube face with a ruler. Choose a datum such that grip capture occurs below 5 cm. At 50 cm and the closest full-box visible gap, send c several times; record median height (px). Set CAL_GAP_FAR_CM, CAL_HEIGHT_FAR_PX, CAL_GAP_NEAR_CM, CAL_HEIGHT_NEAR_PX. Measure GRIP_GAP_CM at safe physical gripping position. Verify CAMERA_CENTER_X for centered cube. Set VISION_CALIBRATED=true only after measurements. Validate gap estimates at intermediate distances (5, 10, 20, 30, 40, 50 cm) and near grip. The fit is gap=A/height+B; a two-point fit is not proof of accuracy. Reject clipped, missing, off-center or out-of-range boxes. If close-range tracking fails, first reposition camera; optional ENABLE_ENCODER_HANDOFF may be used only with a validated last visible HANDOFF_GAP_CM within calibration and no more than 5 cm of final travel. Do not claim 5 cm starting-distance compliance if the cube cannot be seen at that starting position.
8. Send a with gripper open and pivot home to test approach only. Check actual stopping gap and tune GAP_TOLERANCE_CM and movement speeds/steps if needed. If cube already too close or off-center, stop and correct mechanical setup. This version does not pivot to search because cube is specified directly ahead.
9. Test grip on a sacrificial cube, then lift/flip under supervision. Verify no creases, crumpling or slipping. Verify camera line of sight in raised position. Once every test passes, reset robot at true home and send m for full mission. Run only once per reset. Only set RUN_ON_BOOT=true if untethered startup is required and the entire system has passed testing. Keep reverse path clear. The code holds the gripper and stepper energized after the mission; support cube before switching off. Commands are blocking; the physical power cutoff is the emergency stop, not a serial command.
Verification and report data (record measured results, not guesses)
Test	Acceptance criteria	Actual result
5 V regulator	Within motor/camera allowable voltage under load, acceptable temperature	TBD
Approach at 5, 10, 20, 35, 50 cm (3 trials each)	Detect and stop in capture window without collision	TBD
Gripping 50 g test cube	No slip or damage	TBD
Lift/flip	Clear floor; 90 degree horizontal rotation; new face on top	TBD
Carry	Reverse 15 cm commanded; cube stays off floor	TBD
Camera clearance	Unobstructed view while holding cube	TBD
Fault test (remove cube before approach)	No blind movement	TBD


Limits
Software cannot confirm grip force, actual flip angle, missed steps, payload presence or camera clearance without feedback. Use measured mechanical checks and repeated trials. The approach is camera-only; no obstacle avoidance. Verify all pin assignments and actuator mapping against your actual robot. Mechanical load, gear ratio and servo calibration are not supplied, so this is a staged integration baseline, not ready-to-run autonomous code until calibrated. Complete the team member list, design sketches, mechanical torque/grip analysis and report before submission.
Sources
- Prior Team 9 code: https://github.com/Kayakgirl365/team9-milestone-2
- Instructor starter: https://github.com/dashdotrobot/tme441-milestone-3
- HuskyLens object tracking: https://wiki.dfrobot.com/sen0305/docs/22634
