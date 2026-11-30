# Hoverino: bill of materials

## Electronics

| Item | Qty | Notes |
|---|---|---|
| Arduino Uno R3 | 1 | |
| Screw-terminal prototyping shield for the Uno | 1 | As long as the Uno and 13 mm wider on each side (79 × 69 mm), with a perforated area. |
| Radial blower GDSTIME GDB6028, 24 V | 1 | 58 × 56.5 × 28 mm. It runs at 20 V. |
| L298N motor driver module | 1 | 43 × 43 mm, holes on a square of 37 mm. |
| VL53L0X time-of-flight sensor on a TOF0200C board | 1 | |
| Panel module M75-1.3 | 1 | OLED 1.3" (SH1106, I2C), rotary encoder, two buttons. 65 × 35 mm. |
| USB-C power-delivery trigger module, set to 20 V | 1 | 18 × 42 mm. |
| Step-down regulator, 9 V (Pololu D36V6F9) | 1 | For the Arduino. |
| USB-C charger with power delivery that offers 20 V, and its cable | 1 | |
| USB cable for the Arduino | 1 | |
| Jumper wires, and a cable of four wires for the sensor | | The sensor cable runs the length of the tube: about 70 cm. |

## Mechanics

| Item | Qty | Notes |
|---|---|---|
| Acrylic tube, 50 cm long | 1 | Inner diameter 44.3 mm, outer about 50 mm. |
| Table-tennis ball, 40 mm | 1 | |
| Disc of wire mesh, 45 to 50 mm across | 1 | The ball rests on it. |
| Printed parts | | See [`stl/`](stl/). |

## Screws

| Item | Qty | Where |
|---|---|---|
| M3 × 10 screw | 8 | Arduino (4), panel (4) |
| M3 × 12 screw | 4 | L298N |
| M3 nut | 12 | |
| M2 × 6 screw | 2 | Distance sensor, on the tube plug |
| M2 screw with nylon standoff | 4 | Power-delivery module on the shield; thick double-sided tape also does |
| M4 × 40 screw | 2 | Blower: through the wall, the lugs of the blower (28 mm) and the front frame |
| M4 nut | 2 | In the pockets on the front frame |

## Hoverino Q: camera and board

Only for Hoverino Q, the version with the camera (see [`README.md`](README.md)).

| Item | Qty | Notes |
|---|---|---|
| Arduino UNO Q | 1 | **In place of** the Arduino Uno R3: it processes the images of the camera on board. Same form factor as the Uno. |
| USB camera InnoMaker U20CAM-9281M | 1 | Mono, global shutter, board of 32 × 32 mm. It plugs into the USB-C port of the UNO Q: check which adapter its cable needs. |
| M2 × 6 or M2 × 8 screw | 4 | They cut their thread in the printed standoffs. |
| Cable tie | 2 | For the USB cable, on the back of the stand. |
