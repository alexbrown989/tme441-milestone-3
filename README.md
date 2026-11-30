<div align="center">

# 🤖 TME 441 Milestone 3
### AC-Team 9 · Vision-Guided Cube Grip, Lift & Flip

![Board](https://img.shields.io/badge/Board-Arduino%20Mega%202560-00979D?logo=arduino&logoColor=white)
![Camera](https://img.shields.io/badge/Vision-HuskyLens%20Object%20Tracking-orange)
![Baud](https://img.shields.io/badge/Serial-115200%20baud-blue)
![Status](https://img.shields.io/badge/Status-Calibration%20Required-yellow)

</div>

---

## 📌 Overview

The Arduino Mega uses a **HuskyLens** camera in object tracking mode to find a 3-inch cube and estimate the gap from bounding-box height. Encoder-feedback driving (adapted from Milestone 2) closes the distance in bounded increments. Then:

- 🦾 A **servo** closes the gripper
- ⚙️ A **geared stepper** rotates a horizontal pivot to lift and flip the cube 90°
- ↩️ The robot **reverses 15 cm** while holding it

> [!IMPORTANT]
> This is a proposed mechanism and software architecture, **not a verified physical result**. It is a staged integration baseline and is not ready-to-run autonomous code until calibrated. No ultrasonic sensor or AprilTag is required.

### Mission Flow

```mermaid
flowchart LR
    A[🔍 Track cube<br/>HuskyLens] --> B[🚗 Approach<br/>bounded encoder moves]
    B --> C{Gap within<br/>grip window?}
    C -- No --> B
    C -- Yes --> D[🦾 Close gripper]
    D --> E[⚙️ Lift & flip 90°]
    E --> F[↩️ Reverse 15 cm]
    F --> G[✅ Hold]
    B -. lost / off-center .-> X[⛔ Fail-stop]
```

---

## 📁 Repository Layout

```
tme441-milestone-3/
├── tme441-milestone-3.ino   # setup, Serial test menu, mission coordination
├── config.h                 # pins, camera calibration, actuator + mission settings
├── sensors.ino              # cube tracking and camera gap estimation
├── navigation.ino           # approach logic, bounded moves, fail-stop
├── manipulation.ino         # slow servo motion, stepper lift/flip
├── motor_control.h          # ┐
├── driving.ino              # ├ adapted Team 9 M2 PID, driving, dead reckoning
└── odometry.ino             # ┘
```

**Changes from M2 drive code:** speed reduced to 450 ticks/s, PID integral bounded, shorter stall/timeout limits. Retest before loading the cube.

---

## 🚀 Installation

1. Copy the entire `tme441-milestone-3` sketch folder into the root of your fork.
2. Remove the original test-only sketch from the repo root so there is **exactly one** active sketch.
3. Open `tme441-milestone-3/tme441-milestone-3.ino` in Arduino IDE.
4. Select **Arduino Mega or Mega 2560 / ATmega2560**.
5. Install libraries: `Encoder`, `Servo`, `Stepper`, `HUSKYLENS` (same as M2).
6. Upload and open Serial Monitor at **115200 baud**.

> [!NOTE]
> No automatic movement occurs at boot unless explicitly enabled in `config.h`.

---

## 🔌 Wiring (Mega 2560)

### Existing M2 Connections (keep as-is)

| Device | Pins |
|---|---|
| Right motor | DIR `D8` / `D7`, PWM `D9` |
| Left motor | DIR `D11` / `D12`, PWM `D10` |
| Right encoder | `D18` / `D2` |
| Left encoder | `D3` / `D19` |
| HuskyLens (Serial3) | Camera TX → `D15` (RX3), Camera RX → `D14` (TX3) |

### New Connections

| Device | Connects To |
|---|---|
| ULN2003 IN1 / IN2 / IN3 / IN4 | `D22` / `D23` / `D24` / `D25` |
| ULN2003 power + / − | External regulated 5 V / common GND |
| Servo signal | `D26` |
| Servo red / brown (or black) | External regulated 5 V / common GND |
| Stepper motor | ULN2003 keyed connector |
| Mega GND | External supply GND |

> [!WARNING]
> **Power safety**
> - Do **not** connect the external motor rail to the Arduino 5 V output.
> - Verify L7805CV input voltage, heat dissipation, and current capacity under combined load (stepper holding + servo peak).
> - Don't use a rectangular 9 V battery unless its current capability is validated.
> - Keep an accessible power cutoff. Support the payload before cutting actuator power.

> [!TIP]
> A single `Servo` instance on the Mega normally uses Timer5, leaving `D9`/`D10` PWM free. Still verify wheel response after attaching it.

---

## ⌨️ Serial Commands

Single-character commands (newline ignored). All commands are **blocking**.

| Key | Action |
|:---:|---|
| `t` | Unloaded stepper jog, 32 steps each direction |
| `[` / `]` | Jog servo ±2° |
| `g` | Gripper test: open → close → open |
| `f` | One lift/flip |
| `b` | Return pivot (only when empty and path is clear) |
| `d` | Reverse 5 cm |
| `c` | Read camera bounding-box height |
| `a` | Approach only |
| `m` | Full mission (once per reset) |

> [!CAUTION]
> The physical power cutoff is the emergency stop. There is no serial stop command.

---

## 🛠️ Calibration & Test Sequence

<details open>
<summary><b>1. Home & Safe Startup</b></summary>

- With power off, place the pivot in the mechanically defined low capture/home position. No limit switch or position feedback is assumed.
- Disconnect the servo horn/linkage and stepper load before first tests. Support moving assemblies.
- Power on and open Serial Monitor.
</details>

<details>
<summary><b>2. Stepper Check</b> · <code>t</code></summary>

- Confirm coil order and direction.
- Test the regulator under load. Watch for heat and resets.
</details>

<details>
<summary><b>3. Servo / Gripper</b> · <code>[</code> <code>]</code> <code>g</code></summary>

- Jog in 2° steps and verify actual angles and safe travel.
- Install the horn at a known position. Measure open and gentle-closed commands with padded, compliant jaws.
- Set `SERVO_OPEN_DEG`, `SERVO_CLOSED_DEG`, then `GRIP_CALIBRATED = true` only after testing.
- The 1000 to 2000 µs pulse range is a conservative starting point, not a guarantee of travel.
</details>

<details>
<summary><b>4. Pivot / Flip</b> · <code>f</code> <code>b</code></summary>

- Determine `FLIP_STEPS` from the actual gear ratio and a measured 90° rotation. **512 steps** is only nominal for direct drive (2048/rev).
- Confirm direction and clearance with an empty mechanism, then set `PIVOT_CALIBRATED = true`.
- Avoid forced end stops. Manually restore true home before each reset. Missed steps are not detected.
</details>

<details>
<summary><b>5. Drive</b> · <code>d</code></summary>

- Lift the wheels for the first test, then run on the floor with a clear path.
- Confirm encoders count in the expected direction. Retest under dummy load.
</details>

<details>
<summary><b>6. HuskyLens Setup</b></summary>

- Mode: **Object Tracking**, UART **9600**, learn the actual cube as **ID 1**.
- Plain cardboard may track poorly. Confirm the whole near face stays in the box at every starting distance.
- Mount the camera above/behind the gripper if needed, with clear view at capture and during carry.
- A removable visual target may help if allowed, but don't assume permission.
- Do **not** reuse old AprilTag scale constants.
</details>

<details>
<summary><b>7. Vision Gap Calibration</b> · <code>c</code></summary>

Model: **gap = A / height + B**

1. Pick a fixed datum on the robot front so grip capture happens below 5 cm.
2. At 50 cm and at the closest full-box distance, send `c` several times and record the median height (px).
3. Set `CAL_GAP_FAR_CM`, `CAL_HEIGHT_FAR_PX`, `CAL_GAP_NEAR_CM`, `CAL_HEIGHT_NEAR_PX`.
4. Measure `GRIP_GAP_CM` at the safe physical grip position and verify `CAMERA_CENTER_X`.
5. Set `VISION_CALIBRATED = true` only after measuring.
6. Validate at 5, 10, 20, 30, 40, 50 cm and near grip. A two-point fit is not proof of accuracy.

Clipped, missing, off-center, or out-of-range boxes are rejected.

> **Close-range fallback:** reposition the camera first. `ENABLE_ENCODER_HANDOFF` is allowed only with a validated `HANDOFF_GAP_CM` inside the calibration range and no more than 5 cm of final blind travel. Don't claim 5 cm start compliance if the cube isn't visible there.
</details>

<details>
<summary><b>8. Approach Test</b> · <code>a</code></summary>

- Gripper open, pivot home. Check the actual stopping gap.
- Tune `GAP_TOLERANCE_CM` and movement speeds/steps as needed.
- If the cube starts too close or off-center, the robot stops. Fix the setup. (No search pivot, since the cube is specified directly ahead.)
</details>

<details>
<summary><b>9. Full Mission</b> · <code>m</code></summary>

- Test grip on a sacrificial cube, then lift/flip under supervision. Check for creases, crumpling, or slipping.
- Verify camera line of sight in the raised position.
- Reset at true home, then send `m`. Run once per reset.
- Set `RUN_ON_BOOT = true` only if untethered start is required **and** the full system has passed testing.
- Gripper and stepper stay energized after the mission. Support the cube before power-off.
</details>

### ✅ Calibration Flags Checklist

- [ ] `GRIP_CALIBRATED`
- [ ] `PIVOT_CALIBRATED`
- [ ] `VISION_CALIBRATED`
- [ ] `RUN_ON_BOOT` (only if required)

---

## 📊 Verification Results

Record **measured** results, not guesses.

| Test | Acceptance Criteria | Result |
|---|---|:---:|
| 5 V regulator | Within motor/camera voltage limits under load; acceptable temperature | ⏳ TBD |
| Approach (5, 10, 20, 35, 50 cm × 3 trials) | Detects and stops in capture window, no collision | ⏳ TBD |
| Grip (50 g test cube) | No slip or damage | ⏳ TBD |
| Lift / flip | Clears floor; 90° rotation; new face on top | ⏳ TBD |
| Carry | 15 cm reverse; cube stays off floor | ⏳ TBD |
| Camera clearance | Unobstructed view while holding cube | ⏳ TBD |
| Fault test (cube removed) | No blind movement | ⏳ TBD |

---

## ⚠️ Known Limitations

- No feedback for grip force, actual flip angle, missed steps, payload presence, or camera clearance. Rely on mechanical checks and repeated trials.
- Camera-only approach with **no obstacle avoidance**.
- Mechanical load, gear ratio, and servo calibration are not supplied.
- Verify every pin assignment and actuator mapping against the real robot.

### 📝 Before Submission

- [ ] Team member list
- [ ] Design sketches
- [ ] Mechanical torque / grip analysis
- [ ] Final report

---

## 🔗 References

- [Prior Team 9 code (Milestone 2)](https://github.com/Kayakgirl365/team9-milestone-2)
- [Instructor starter repo](https://github.com/dashdotrobot/tme441-milestone-3)
- [HuskyLens object tracking docs](https://wiki.dfrobot.com/sen0305/docs/22634)
