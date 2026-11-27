# Hoverino: firmware

The sketch in [`hoverino/`](hoverino/) runs the levitator on an Arduino Uno R3. Every 50 ms it reads the height of the ball, computes the PID and sets the speed of the blower. It is driven from the panel (display, knob, two buttons) or from the PC over the serial port.

It has been run on the first prototype: with the default gains the ball reaches 300 mm in about 4 s, without overshoot, and stays within ±7 mm.

## Loading it

1. Open `hoverino/hoverino.ino` with the Arduino IDE.
2. Install two libraries from the Library Manager: **U8g2** and **VL53L0X** (by Pololu). The sketch was built with versions 2.36.19 and 1.3.1.
3. Check the pin map and the zero of the height (below).
4. Choose the board «Arduino Uno» and upload.

The sketch takes 92 % of the flash of the Uno.

## Pin map

The pins are in `hoverino/hw_pins.h`, the only file to change when the wiring changes. It holds two pin maps, and `HOVERINO_WIRING` at its top chooses one.

| Signal of the panel | Pin map 1: the wiring diagram | Pin map 2: the first prototype |
|---|---|---|
| CON, the CONFIRM button | D6 | D12 |
| SDA of the display | A4 | D11 |
| SCL of the display | A5 | D10 |
| PSH, the push of the knob | D5 | D9 |
| TRA, knob A | D2 | D8 |
| TRB, knob B | D4 | D7 |
| BAK, the BACK button | D7 | D6 |

- **In both** the distance sensor is on A4 and A5, and the blower on D3.
- **The file is set to 2**, the one that has run on a board. Set it to 1 to follow the [wiring diagram](../../hardware/wiring.pdf): pin map 1 compiles but has not been run yet.
- **With pin map 2** the display has a bus of its own, driven in software, because only A4 and A5 have hardware I2C.
- **D13 cannot be used** for the panel: the on-board LED holds it low.

## The zero of the height

The sensor is at the top and measures the distance of the ball below it. `H_TUBE_MM` in `hoverino/src/config.h` is the distance it reads with the ball at rest, so that the height reads 0 there. It is 488 mm on the first prototype: **measure it on yours**.

In the same file, `ENCODER_REVERSED` turns the direction of the knob round.

## Controls

Main screen:

| Control | Blower stopped | Blower running |
|---|---|---|
| Knob | reference, 10 mm per click (50 to 450 mm) | the same, live |
| Knob push | menu | menu; the blower keeps running |
| CONFIRM | start | sends the event NEXT to the PC |
| BACK | clear the alarm | stop |
| BACK held 1 s | stop, from any screen | |

Menu: the knob moves the cursor or changes the value, a push starts and ends editing, BACK cancels, CONFIRM closes.

| Item | What it sets |
|---|---|
| Scenario | Starts one of the three scenarios (below). |
| Mode | On-board PID, or PWM from the PC. Changing it stops the blower. |
| Preset | P low, P high, PI, PID, custom. |
| Kp, Ki, Kd | The gains, live. |
| Anti-windup | On or off. |
| Fault | A software fault on the measurement, live. |
| Sensor, Info | Read only: the reading of the sensor, version and timing. |

The settings are saved on the board. After a reset the blower is always stopped.

## Scenarios

A scenario is a short list of gain settings to step through in class, to show what one term of the PID does. It runs without the PC.

| Scenario | It varies | Fixed | Reference | Steps |
|---|---|---|---|---|
| 1 P | Kp | Ki 0, Kd 0 | 400 mm | 0.30, 0.40, 0.50, 0.60 |
| 2 PI | Ki | Kp 0.30, Kd 0 | 300 mm | 0, 0.03, 0.05, 0.15 |
| 3 PID | Kd | Kp 0.50, Ki 0.20 | 300 mm | 0, 0.06, 0.20, 0.80 |

- **Every step starts from rest.** A push of the knob stops the blower; when the ball has been down for half a second the blower starts again by itself, with the gains of the next step.
- **CONFIRM** starts the first step. **BACK** stops, then leaves the scenario.
- **Nothing is saved.** The gains and the reference of before come back when the scenario ends.

What the steps showed on the first prototype:

- **1, P only.** No value of Kp is good. A higher gain brings the ball closer to the reference and makes it oscillate more: from floating 355 mm below the reference (0.30) to bouncing between the bottom and the plug (0.60).
- **2, the integral.** It takes the error away, and too much of it takes the stability away. Without it the ball does not leave the bottom; with 0.05 it reaches the reference in about 16 s; with 0.15 it bounces.
- **3, the derivative.** It makes the loop usable. Without it the ball bounces; with 0.20 it is at the reference in about 4 s, without overshoot; with 0.80 the noise of the sensor goes into the blower.

## Serial protocol

115200 baud, text lines.

**Out, every 50 ms:**

```
D,<t_ms>,<mode C|I|N>,<state S|R>,<h_mm>,<h_raw_mm>,<status 0 ok|1 stale|2 invalid>,<pwm>,<ref_mm>,<fault 0-4>,<p>,<i>,<d>
```

**Events,** `E,<t_ms>,...`: START, STOP, NEXT; ALARM,SENSOR and ALARM,PC; MODE,<letter>; FAULT,<n>; SCN,<n> when a scenario starts or changes step (10 times the scenario plus the step; 0 when it ends).

Lines starting with `#` are information: the boot banner, the reply to `?`, and `# ERR` for a rejected command.

**In:**

| Command | Meaning |
|---|---|
| `U <0-255>` | PWM, in the PC mode only. It must be repeated: see «Safety». |
| `S` / `X` | Start / stop. |
| `M C` / `M I` | Mode: PWM from the PC / on-board PID. It stops the blower. |
| `R <0-500>` | Reference, in mm. |
| `G <kp> <ki> <kd>` | PID gains, 0 to 10. |
| `A 0` / `A 1` | Anti-windup off / on. |
| `F <0-4>` | Software fault: none, freeze, offset of +50 mm, spikes of ±150 mm, dropout. |
| `N <0-3>` | Start scenario 1, 2 or 3; 0 leaves it. `N` alone goes to the next step. |
| `?` | Settings, sensor and timing. |

**Opening the port.** Opening the serial port normally resets the Uno. To avoid it, open the port with DTR and RTS off, then send an empty line and wait 0.2 s before the first command.

## Safety

- **Power-up and reset:** the blower is stopped. It starts only with CONFIRM or `S`.
- **PID mode:** the start is refused without a valid reading, and 1 s without one stops the blower (alarm SENSOR LOST).
- **PC mode:** 500 ms without a `U` command stop the blower (alarm PC LOST); so do 5 s without a valid reading.
- **Faulty readings** count as invalid, never as «ball at the bottom». A sensor that stops answering is started again.

## The code

| Path | What it is |
|---|---|
| `hoverino/hoverino.ino` | The loop: it only connects the parts below. |
| `hoverino/src/` | All the logic: PID, measurement and faults, safety, scenarios, menu, protocol. It does not depend on Arduino. |
| `hoverino/hw_*` | The thin hardware layer: sensor, display, knob and buttons, storage, pins. |
