# ChronoArm-3D — 3-DOF Teach-and-Replay Cobot Arm with I2C Telemetry & Safety Curtain

> **An Arduino Uno R3 robotics project** built and verified in **Autodesk Tinkercad Circuits**, featuring manual 3-axis potentiometer teaching, 24-pose waypoint memory, synchronized cubic smoothstep playback, an I2C 16×2 LCD telemetry HUD, a PIR workspace safety curtain, and a hardware emergency stop lockout.

🔗 **Live Tinkercad Circuit:** [ChronoArm-3D on Tinkercad](https://www.tinkercad.com/things/1C8AvG5u1Tf/editel?returnTo=%2Fdashboard)  
🎬 **Narrated Showcase Video:** [ChronoArm-3D_Showcase.mp4](ChronoArm-3D_Showcase.mp4) ([Subtitles .srt](ChronoArm-3D_Showcase.srt))

---

## Visual Overview

| Clean Breadboard Wiring | Live Smoothstep Replay |
| :---: | :---: |
| ![ChronoArm-3D Wiring](assets/chronoarm_wiring.png) | ![ChronoArm-3D Simulation](assets/chronoarm_simulation.png) |

| Schematic Sheet 1 | Schematic Sheet 2 |
| :---: | :---: |
| ![Schematic Sheet 1](assets/chronoarm_schematic.png) | ![Schematic Sheet 2](assets/chronoarm_schematic_sheet2.png) |

| Firmware Architecture | PIR Safety Hold & E-Stop |
| :---: | :---: |
| ![Firmware Architecture](assets/chronoarm_firmware.png) | ![PIR Safety Hold](assets/chronoarm_hold.png) |

---

## System Architecture & Key Features

- **3-DOF Servo Kinematics (`D8`–`D10`):** Controls Base (`0°–180°`), Shoulder (`20°–160°`), and Elbow (`15°–165°`) micro servos via `Servo.h` (Timer1) powered from an isolated **`4×AA` `6.0V` battery rail**, sharing a common ground loop with the Arduino Uno `GND`.
- **Manual Teach Mode (`A0`–`A2`):** Three `10 kΩ` potentiometers jog each joint smoothly with a `2°` hysteresis deadband and `3.5°/tick` (`20 ms`) slew limiter.
- **24-Waypoint Recorder & Smoothstep Replay (`D2`–`D3`, `A3`):** Stores up to `24` 3-axis poses (`Btn1 RECORD`) and replays trajectories (`Btn2 PLAY/PAUSE`) using integer `Q8` cubic smoothstep easing ($3u^2 - 2u^3$) with live `A3` step-duration scaling (`2400 ms` slow down to `449 ms` fast) and `350 ms` waypoint dwell.
- **Dual Cobot Safety Supervision (`D5`–`D6`):**
  - **PIR Safety Curtain (`D6`):** Freezes all servos mid-arc on motion (`! SAFETY HOLD !`, flashing Yellow RGB), then auto-resumes smoothly without jumping after `300 ms` of clear sensor output.
  - **Hardware Emergency Stop (`D5`):** Immediately locks motion (`!! E-STOP LOCK !`, flashing Red RGB + `650 ms` piezo alarm) and rejects `RECORD`/`PLAY`/`HOME` inputs until cleared by a second `E-STOP` press.
- **Home Centering & Long-Press Wipe (`D4`):** Short-click (`<1.2s`) slews all joints to `90° / 90° / 90°` (Cyan RGB) and returns to `TEACH` on `>=6°` pot movement; holding `>1.2s` wipes all stored waypoints (`MEMORY CLEARED!`).
- **Compact Direct `Wire.h` I2C LCD Driver (`A4`/`A5`):** Drives the `MCP23008`-based `LCD 16x2 (I2C)` at `0x20` (`GP1=RS`, `GP2=EN`, `GP3–GP6=D4–D7`, `GP7=Backlight`) with `180 ms` diff-only row updates alongside a non-blocking `micros()` piezo buzzer (`D7`), keeping compiled firmware compact for Tinkercad's simulator.

---

## Repository Contents

| File | Description |
|---|---|
| [chrono_arm_3d.ino](chrono_arm_3d.ino) | Verified Arduino Uno R3 firmware (`Wire.h` MCP23008 LCD + `Servo.h` + 6-state FSM) |
| [wiring_and_bom.md](wiring_and_bom.md) | Complete BOM, split-rail breadboard layout, and pin-by-pin color-coded wiring table |
| [ChronoArm-3D_Showcase.mp4](ChronoArm-3D_Showcase.mp4) | `1080p` narrated project showcase video with embedded soft subtitles |
| [ChronoArm-3D_Showcase.srt](ChronoArm-3D_Showcase.srt) | Time-aligned English `.srt` subtitle track |
| [assets/](assets/) | Verified Tinkercad wiring, schematic (Sheets 1 & 2), simulation state captures, and firmware diagram |

---

## Simulation Verification Results (All 6 Checks Passed)

| Test | Scenario | Verified Behavior in Tinkercad |
|---|---|---|
| **1. Manual Teach** | Potentiometers `A0`–`A2` | **Blue RGB**, smooth 3-servo jog, live LCD `TEACH STEPS:00` / `B108 S053 E015` |
| **2. Record & Serial `L`** | `Btn1 (D2)` ×3 + `L` | Dual-tone chime, `SAVED STEP #01..#03`, Serial `L` lists `STEPS:03` coordinates |
| **3. Smoothstep Replay** | `Btn2 (D3)` + `Pot 4 (A3)` | **Green RGB**, `PLAY STEP 01/03`, `A3` sweep scales step duration (`2400 ms` → `530 ms`), clean pause/resume |
| **4. PIR Safety Curtain** | `PIR (D6)` trigger & clear | Mid-arc freeze, **flashing Yellow RGB**, `! SAFETY HOLD !`, zero-jump `RESUMED` after `300 ms` |
| **5. Emergency Stop** | `Btn4 (D5)` lock & reset | Instant halt, **flashing Red RGB** + alarm, `[LOCKED]` ignores inputs, 2nd press returns to `TEACH` |
| **6. Home & Clear** | `Btn3 (D4)` short & `>1.2s` | Short-click **Cyan RGB** centers to `B090 S090 E090`; hold `>1.2s` wipes memory (`STEPS:00`) |
