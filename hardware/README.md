# Hoverino: hardware

A table-tennis ball floats in a vertical acrylic tube, 50 cm long, on the air of a radial blower. A time-of-flight sensor at the top of the tube measures the height of the ball, and an Arduino Uno sets the speed of the blower to hold the ball at the height asked for.

![Render of the base of Hoverino, from the front](renders/hoverino_front.jpg)

| Here | What it is |
|---|---|
| [`bill-of-materials.md`](bill-of-materials.md) | What to buy. |
| [`stl/`](stl/) | The parts to print, with how to print each one. |
| [`renders/`](renders/) | Renders of the assembled prototype. |
| [`wiring.pdf`](wiring.pdf) | The wiring diagram (below). |

**Status.** The control works on a first prototype. The printed parts are a new design, drawn around the same components, and **have not been printed yet**, except the camera stand.

## Hoverino and Hoverino Q

The parts here build two versions of the same levitator:

- **Hoverino.** Base, blower, tube and plug, with an Arduino Uno R3: PID control, sensor faults, the digital twin on the PC.
- **Hoverino Q.** Hoverino plus the camera stand, with a global-shutter camera (InnoMaker U20CAM-9281M) that looks at the tube, and an **Arduino UNO Q in place of the Uno R3**: the UNO Q processes the images of the camera on board. It is the version for visual servoing and data-driven control, and the one named on the socket of the base.

The UNO Q has the form factor of the Uno, so it goes in the same place on the base. The firmware in [`software/firmware/`](../software/firmware/) is written for the Uno R3; the version for the UNO Q is not published yet.

## How it is made

- **Base.** One printed piece holds everything. Along its long side: the motor driver, the house of the blower with the socket of the tube on top, the Arduino with its screw shield, and the panel, tilted towards whoever uses it.
- **Blower.** It stands on its side inside its house, between two walls, held by two screws that go through both, with the outlet looking up into a short duct that ends in the socket of the tube.
- **Tube.** It is pushed into the socket. A disc of wire mesh lies at the bottom of the socket, under the tube: the ball rests on it.
- **Tube plug.** A cap over the top of the tube. It carries the distance sensor, which looks down the tube, and it is open at the sides to let the air out.
- **Paddle.** It slides through the plug, in front of the sensor: it is the sensor fault of the demos.
- **Panel.** A display, a knob and two buttons: Hoverino runs its demos without a PC.
- **Power.** One USB-C charger. A power-delivery module gives 20 V for the blower, and a small regulator makes 9 V for the Arduino.
- **Camera (Hoverino Q).** A stand for the global-shutter USB camera that looks at the tube. It sits on a rod that goes under the base, on either side.

| From behind | Hoverino Q, with the camera stand |
|---|---|
| ![Render of the base from behind, with the motor driver and the wires along the rear edge](renders/hoverino_rear.jpg) | ![Render of Hoverino with the camera stand behind the tube](renders/hoverino_camera.jpg) |

The pictures are renders. The printed parts are the ones in [`stl/`](stl/); the blower, the boards and the wires are simplified stand-ins. The renders were made before the two screw holes of the blower were added to the front frame and before the base was narrowed from 80 to 76 mm, so they do not show either.

## Wiring

![Wiring diagram](wiring.png)

| What | Where it goes |
|---|---|
| Blower | L298N, channel 1: OUT1 and OUT2 |
| L298N | ENA to D3, with the ENA jumper removed; IN1 to 5 V; IN2 to GND; supply 20 V |
| Distance sensor | SDA and SCL (the same pins as A4 and A5), 5 V, GND |
| Panel | display on SDA and SCL; knob and buttons on D2 and D4 to D7 |
| 20 V | from the power-delivery module to the L298N and to the 9 V regulator |
| 9 V | from the regulator to VIN of the Arduino, with the grounds in common |

- **L298N.** Take off the jumper of its 5 V regulator: its logic is fed by the 5 V of the Arduino.
- **PC and charger together.** With 9 V on VIN the Uno disconnects the 5 V of the USB by itself, so the PC can stay connected. On a clone, check that the comparator that does this is there.
- **Polarity.** VIN comes after the protection diode of the Arduino: mark the polarity on the terminals of the shield.
- **Other pins.** The first prototype has the panel on D6 to D12. The firmware knows both pin maps: see [`software/firmware/`](../software/firmware/).

## Assembly

1. **Arduino nuts.** Turn the base upside down, drop four M3 nuts into the wells under it and close each well with a piece of tape.
2. **L298N nuts.** Put four M3 nuts in the pockets on the inner face of the blower wall. Once the blower is in they cannot be reached, but they stay closed in there.
3. **Blower.** Slide it in from the long side where the USB port of the Arduino will be, between the wall and the front frame. Push the two M4 screws in from the back of the wall, through the lugs of the blower and the front frame, and hold each nut in its pocket on the frame while you tighten. Stop when the blower no longer moves: the frame bends if you go on. Pass the wires of the blower over the wall, through the notch at the top.
4. **L298N.** Screw it on the outer face of the wall, with the supply terminal and the pin header towards the rear edge of the base. OUT1 and OUT2 are then on top, next to the wires of the blower.
5. **Arduino, shield, panel.** After the blower: with the Arduino in place, the lower nut of the blower is hard to reach. Screw the Arduino from above and the panel on its tilted support. The power-delivery module and the 9 V regulator go on the perforated part of the shield.
6. **Tube.** Lay the mesh in the socket, push the tube in, drop the ball in.
7. **Plug.** Screw the sensor on the plug and push the plug onto the tube. Bring the cable down the tube with the clips, away from the air intake of the blower.

Screw sizes are in the [bill of materials](bill-of-materials.md).
