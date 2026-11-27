# Hoverino

<img src="hardware/renders/hoverino.jpg" width="380" align="right" alt="Render of Hoverino: a ball floating in a clear tube above the printed base">

Hoverino is an air levitator: a table-tennis ball in a vertical tube, held up by the air of a blower and controlled by an Arduino Uno. A distance sensor at the top of the tube measures the height of the ball.

It is used in class to show PID control on a real plant: the effect of each term, sensor faults, and the comparison with a digital twin running on the PC.

It is one of the [SysteMINI](https://github.com/AleGiuseppi/SysteMINI), the small control systems of the course «Automazione» at Sapienza University of Rome.

| Folder | What it is |
|---|---|
| [`hardware/`](hardware/) | How Hoverino is built: description, bill of materials, parts to print, renders, wiring. |
| [`software/`](software/) | The firmware for the board and the PC program with the digital twin. |

**Status.** The on-board PID holds the ball on the first prototype. The printed parts published here are a new design and have not been printed yet.

<br clear="right">

## Licence

© 2026 Alessandro Giuseppi. Everything in this repository (parts to print, diagrams, documents, firmware and programs) is released under the [Creative Commons Attribution-NonCommercial 4.0 International](LICENSE) licence (CC BY-NC 4.0).

- **Allowed:** using, building, changing and sharing it for research, teaching and personal use, giving credit: «Hoverino, Alessandro Giuseppi, Sapienza University of Rome», with a link to this repository.
- **Not allowed:** commercial use. For that, contact the author.

## Acknowledgements

The first prototype of the levitator was built by Matteo Proietti for his bachelor's thesis at Sapienza University of Rome, «Progetto e realizzazione di una piattaforma di validazione di leggi di controllo basata su un levitatore ad aria» (academic year 2025/2026). The printed parts here were designed anew for this project.
