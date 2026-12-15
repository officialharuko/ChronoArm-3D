# ChronoArm-3D — Electrical Engineering Wiring, Layout & BOM Reference

## 1. Bill of Materials (Native Tinkercad Components)

| Designator | Qty | Tinkercad Component Name | Value / Inspector Setting | Role in Circuit |
|---|---|---|---|---|
| U1 | 1 | Arduino Uno R3 | Default (`5V` logic) | Main motion & state-machine controller |
| BB1 | 1 | Breadboard | Full-size (`63` columns) | Split-rail distribution, buttons & LED wiring |
| SV1–SV3 | 3 | Micro Servo | Default | Base (`0°–180°`), Shoulder (`20°–160°`), Elbow (`15°–165°`) |
| BT1 | 1 | 1.5V Battery | `Count = 4` (`6.0V`) | Dedicated servo power rail |
| LCD1 | 1 | LCD 16x2 (I2C) | `MCP23008-based`, Address `32` (`0x20`) | Flicker-free live telemetry HUD |
| RV1–RV4 | 4 | Potentiometer | `10 kΩ` default | 3× manual joint jog dials + 1× playback speed dial |
| SW1–SW4 | 4 | Pushbutton | Normally-open tactile | `RECORD`, `PLAY/PAUSE`, `HOME/CLEAR`, `E-STOP` |
| PIR1 | 1 | PIR Sensor | Default | Cobot workspace safety curtain |
| D1 | 1 | LED RGB | `Common Cathode` | Visual mode & safety-state indicator |
| R1–R3 | 3 | Resistor | `220 Ω` | RGB current-limiting resistors |
| BZ1 | 1 | Piezo | Passive buzzer | Audible feedback chimes & fault alarm |

## 2. Split Power Rail Architecture & Breadboard Layout
- **Top `+` Rail (`6V` Servo Rail, Orange):** Fed exclusively by `4×1.5V AA` Battery `(+)` to supply the three Micro Servo red power leads. **Never tie `6V` to Arduino `5V`.**
- **Bottom `+` Rail (`5V` Logic Rail, Red):** Fed by Arduino `5V` to supply the `LCD 16x2 (I2C)`, `PIR Sensor`, and all four `10 kΩ` potentiometers.
- **Common `GND` (`-` Rails, Black):** Ties Arduino `GND`, `6V` Battery `(-)`, Top `-` rail, and Bottom `-` rail together through a clean outer-left jumper loop so all servo PWM signals share a ground reference.
- **Midpoint Rail Check:** Tinkercad's full-size (`63`-column) breadboard has continuous `+` and `-` rails across the center.
- **Left-to-Right Breadboard Zone Map:**
  - `Cols 4–22` (Lower half): `RV1` (`Base`, `A0`, cols `4–6`), `RV2` (`Shoulder`, `A1`, cols `9–11`), `RV3` (`Elbow`, `A2`, cols `14–16`), `RV4` (`Speed`, `A3`, cols `20–22`)
  - `Cols 25–45` (Centered across center trench `E–G`): `SW1` (`RECORD`, `D2`, cols `25–27`), `SW2` (`PLAY`, `D3`, cols `31–33`), `SW3` (`HOME`, `D4`, cols `37–39`), `SW4` (`E-STOP`, `D5`, cols `43–45`)
  - `Cols 47–52`: `BZ1` (`Piezo`, `D7` / `GND`)
  - `Cols 54–57`: `D1` (`LED RGB Common Cathode`, Row D `R-K-B-G` at cols `54–57`) + `R1–R3` (`220 Ω` across `E–G` at cols `54, 56, 57`) -> `D11 (Red)`, `D13 (Blue)`, `D12 (Green)`

## 3. Pin-by-Pin Wiring Table & Wire Color Standard

| Component | Component Pin | Connect To | Wire Color | Notes |
|---|---|---|---|---|
| Power / GND | Uno `GND` & Battery `-` | Both Breadboard `-` rails | Black | Common reference for logic, sensors & servo PWM |
| Logic `5V` Rail | Uno `5V` | Bottom Breadboard `+` rail | Red | Supplies I2C LCD, PIR sensor & 4 potentiometers |
| Servo `6V` Rail | `4×AA` Battery `+` | Top Breadboard `+` rail | Orange | Dedicated servo power; isolated from Uno `5V` |
| Base Servo (`SV1`) | Signal / Power / GND | `D8` / Top `+` (`6V`) / Top `-` | Yellow / Orange / Black | Timer1 `Servo.h` (`0°–180°`) |
| Shoulder Servo (`SV2`) | Signal / Power / GND | `D9` / Top `+` (`6V`) / Top `-` | Green / Orange / Black | Timer1 `Servo.h` (`20°–160°`) |
| Elbow Servo (`SV3`) | Signal / Power / GND | `D10` / Top `+` (`6V`) / Top `-` | Blue / Orange / Black | Timer1 `Servo.h` (`15°–165°`) |
| `LCD 16x2 (I2C)` | `VCC` / `GND` / `SDA` / `SCL` | Bottom `+` (`5V`) / Bottom `-` / `A4` / `A5` | Red / Black / White / Gray | Keep `MCP23008-based`, Address `32` (`0x20`) |
| Pot 1 (`Base`) | `Term 1` / `Wiper` / `Term 2` | Bottom `-` / `A0` / Bottom `+` (`5V`) | Black / Yellow / Red | Manual teach jog for Base (`0°–180°`) |
| Pot 2 (`Shoulder`) | `Term 1` / `Wiper` / `Term 2` | Bottom `-` / `A1` / Bottom `+` (`5V`) | Black / Green / Red | Manual teach jog for Shoulder (`20°–160°`) |
| Pot 3 (`Elbow`) | `Term 1` / `Wiper` / `Term 2` | Bottom `-` / `A2` / Bottom `+` (`5V`) | Black / Blue / Red | Manual teach jog for Elbow (`15°–165°`) |
| Pot 4 (`Speed`) | `Term 1` / `Wiper` / `Term 2` | Bottom `-` / `A3` / Bottom `+` (`5V`) | Black / Purple / Red | Live playback step speed (`2.4s` slow to `0.45s` fast) |
| Btn 1 (`RECORD`) | `Term 1a` / `Term 2a` | `D2` / Top `-` (`GND`) | Turquoise / Black | `INPUT_PULLUP` (stores current pose) |
| Btn 2 (`PLAY`) | `Term 1a` / `Term 2a` | `D3` / Top `-` (`GND`) | Purple / Black | `INPUT_PULLUP` (toggles playback / pause) |
| Btn 3 (`HOME`) | `Term 1a` / `Term 2a` | `D4` / Top `-` (`GND`) | White / Black | `INPUT_PULLUP` (short = `90/90/90`; `>1.2s` = wipe) |
| Btn 4 (`E-STOP`) | `Term 1a` / `Term 2a` | `D5` / Top `-` (`GND`) | Brown / Black | `INPUT_PULLUP` (hardware lockout / fault reset) |
| `PIR Sensor` | `SIG` / `PWR` / `GND` | `D6` / Bottom `+` (`5V`) / Bottom `-` | Pink / Red / Black | `HIGH` triggers Cobot Safety Hold in playback |
| `Piezo` | `Positive (+)` / `Negative (-)` | `D7` / Top `-` (`GND`) | Yellow / Black | Non-blocking `micros()` square-wave chimes & alarm |
| `LED RGB` | `Red` / `Cathode` / `Blue` / `Green` | `D11` (`220 Ω`) / Top `-` / `D13` (`220 Ω`) / `D12` (`220 Ω`) | Red / Black / Blue / Green | Verify exact Tinkercad pin tooltip (`R-K-B-G` order) |
