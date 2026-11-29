# Hoverino

<img src="hardware/renders/hoverino.jpg" width="380" align="right" alt="Render of Hoverino: a ball floating in a clear tube above the printed base">

Hoverino is an air levitator: a table-tennis ball in a vertical tube, held up by the air of a blower and controlled by an Arduino Uno. A distance sensor at the top of the tube measures the height of the ball.

It is used in class to show PID control on a real plant: the effect of each term, sensor faults, and the comparison with a digital twin running on the PC.

It is one of the [SysteMINI](https://github.com/AleGiuseppi/SysteMINI), the small control systems that I use for the course «Automazione» at Sapienza University of Rome.

Note that this repository contains optional components to build Hoverino Q, a variant that includes a global shutter camera used to demonstrate camera-based visual servoing control and advanced data-driven intelligent control systems. This version requires an Arduino UNO Q for on-board image processing.

The repository is still a work in progress (especially regarding its documentation that was automatically generated) but with some awareness it can already be used to build your own Hoverino. Do not hesitate to contact me directly by email if you have any doubts.

| Folder | What it is |
|---|---|
| [`hardware/`](hardware/) | How Hoverino is built: description, bill of materials, parts to print, renders, wiring. |
| [`software/`](software/) | The firmware for the board and the PC program with the digital twin. |

<br clear="right">

## Licence

© 2026 Alessandro Giuseppi. Everything in this repository (parts to print, diagrams, documents, firmware and programs) is released under the [Creative Commons Attribution-NonCommercial 4.0 International](LICENSE) licence (CC BY-NC 4.0).

- **Allowed:** using, building, changing and sharing it for research, teaching and personal use, giving credit: «Hoverino, Alessandro Giuseppi, Sapienza University of Rome», with a link to this repository.
- **Not allowed:** commercial use. For that, contact the author.

## Acknowledgements

This work was partially funded and supported by [Automation Intelligence and Control](https://www.ai-co.eu) (AI-CO), a startup of Sapienza University of Rome.

A first prototype of the levitator was built by Matteo Proietti for his bachelor's thesis at Sapienza University of Rome (academic year 2025/2026). Hoverino does not share any code or printed part with that work and was instead designed from scratch to give priority to teaching and the camera-based applications. 
