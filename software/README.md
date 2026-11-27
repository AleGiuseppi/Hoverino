# Hoverino: software

| Folder | What it is | Runs on |
|---|---|---|
| [`firmware/`](firmware/) | The sketch to load on the board: on-board PID, panel with display and knob, three classroom scenarios, serial protocol. | Arduino Uno R3 |
| [`digital-twin/`](digital-twin/) | The PC program: it drives Hoverino over USB, plots it live and runs a simulated Hoverino beside the real one. | PC, with Python |

**Where to start.**
- **With the board:** load the firmware. Hoverino then works by itself, from its panel. The PC program is an addition.
- **Without the board:** start the PC program and choose «Simulated Hoverino» as the source. Everything works on the model.

The two talk over the USB serial port, with text lines at 115200 baud. The protocol is described in [`firmware/`](firmware/README.md#serial-protocol).
