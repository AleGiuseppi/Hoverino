# Hoverino: PC program and digital twin

A desktop window to drive Hoverino from the PC, plot it live and compare it with its digital twin: a simulated Hoverino that runs beside the real one. It also works alone, without the board.

![The window, connected to the prototype](console.png)

## Starting it

On Windows, double-click `run.bat`. Or, from this folder:

    python -m pip install -r requirements.txt
    python -m hoverino

It needs Python 3 with PySide6, pyqtgraph, numpy and pyserial.

## What is on the window

- **Tube (left).** The ball at its measured height, the reference as a dashed line, the blower turning with the PWM.
- **Plots (top right).** Height and reference, PWM, and the three terms of the PID, over the last 30 s.
- **Commands (bottom right).**
  - **Source:** the serial port of the board, or «Simulated Hoverino». The port is opened without resetting the board.
  - **Run:** start and stop, and the mode: on-board PID, or PWM from the PC.
  - **Reference and controller:** reference, presets, the three gains, anti-windup.
  - **Manual PWM:** in the PC mode, while running.
  - **Software fault:** the faults the firmware can inject on the measurement.
  - **Scenario:** starts one of the three scenarios of the firmware and steps through it.
  - **Twin and recording:** below.
- **Menus.** Light or dark theme, Italian or English.

What is changed from the panel of the board shows up on the window too.

## The digital twin

With a real board, a simulated Hoverino runs beside it. It gets the same settings (mode, start and stop, reference, gains, faults) and, in the PC mode, the same PWM. **It never gets the measured height:** it regulates on its own model. It shows as a dashed ball in the tube and as dashed curves in the plots, so the gap between model and reality is what you see.

- **In the PID mode** both loops are closed, the two heights stay close, and the difference tells how well the model reproduces the closed loop.
- **In the PC mode** the twin is in open loop like the real ball, and the two drift apart: that drift is the error of the model, integrated.

**The model is provisional.** Its parameters, in `hoverino/twin_params.json`, were fitted to two PID runs on the first prototype. On a third run the height error was 9 mm rms, and at most 45 mm during the lift-off. A proper identification is still to be done.

## Recording

**Record** writes a CSV file in `recordings/`, in this folder, named with date and time. The first lines, starting with `#`, are the settings. Then one line per period: time, mode, state, height, raw height, status, PWM, reference, fault, the three PID terms, and the height and PWM of the twin.

## Safety

- Stop, disconnecting and closing the window all send the stop command first.
- In the PC mode the window sends the PWM ten times a second. If it freezes, the firmware stops the blower by itself after 500 ms.

## The code

| Path | What it is |
|---|---|
| `hoverino/twin.py` | The model of the ball in the tube, and the simulated Hoverino built around it: the PID of the firmware, modes, safety, protocol. |
| `hoverino/twin_params.json` | The parameters of the model. |
| `hoverino/protocol.py` | The text protocol of the firmware. |
| `hoverino/links.py` | The two sources: serial port and simulated board. |
| `hoverino/console.py` | The program without its window: commands, history, twin, recording. |
| `hoverino/gui/` | The window. |
