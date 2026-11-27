"""Where the data come from: the board on a serial port, or the simulated Hoverino.

Both links have the same four calls: open(), close(), write(line), poll() -> lines that arrived.
"""
from __future__ import annotations

import time
from typing import Callable, Optional

from .twin import TS, SimulatedHoverino


class SimLink:
    """The simulated Hoverino, advanced in real time: one period every 50 ms of the clock."""

    is_simulated = True

    def __init__(self, sim: Optional[SimulatedHoverino] = None, clock: Callable[[], float] = time.monotonic):
        self.sim = sim or SimulatedHoverino()
        self._clock = clock
        self._next = None
        self.name = "simulated"

    def open(self) -> None:
        self._next = self._clock()

    def close(self) -> None:
        self._next = None

    def write(self, line: str) -> None:
        self.sim.write(line)

    def poll(self) -> list[str]:
        if self._next is None:
            return []
        lines: list[str] = []
        now = self._clock()
        if now - self._next > 1.0:            # the window was frozen: do not replay the lost time
            self._next = now
        while now >= self._next:
            lines += self.sim.step()
            self._next += TS
        return lines


class SerialLink:
    """The board on a serial port, opened without resetting it."""

    is_simulated = False

    def __init__(self, port: str, baudrate: int = 115200):
        self.name = port
        self._port = port
        self._baudrate = baudrate
        self._ser = None
        self._buf = b""

    def open(self) -> None:
        import serial                         # imported here: the simulated link needs no pyserial
        ser = serial.Serial()
        ser.port = self._port
        ser.baudrate = self._baudrate
        ser.timeout = 0
        ser.write_timeout = 0.2
        ser.dtr = False                       # applied at open: no reset pulse to the Uno
        ser.rts = False
        ser.open()
        self._ser = ser
        self._buf = b""
        # Opening the port puts a stray byte on the line: a lone newline closes that broken line,
        # so that the first real command is not lost (firmware/README.md).
        ser.write(b"\n")

    def close(self) -> None:
        if self._ser is not None:
            try:
                self._ser.close()
            finally:
                self._ser = None

    def write(self, line: str) -> None:
        if self._ser is not None:
            self._ser.write(line.encode("ascii", "replace") + b"\n")

    def poll(self) -> list[str]:
        if self._ser is None:
            return []
        waiting = self._ser.in_waiting
        if waiting:
            self._buf += self._ser.read(waiting)
        lines = []
        while b"\n" in self._buf:
            raw, self._buf = self._buf.split(b"\n", 1)
            lines.append(raw.decode("ascii", "replace").strip())
        if len(self._buf) > 4096:             # no newline for a long time: not our board
            self._buf = b""
        return lines


def list_ports() -> list[tuple[str, str]]:
    """(device, description) of the serial ports, the likely Arduino ones first."""
    try:
        from serial.tools import list_ports as lp
    except ImportError:
        return []
    ports = [(p.device, p.description or p.device) for p in lp.comports()]

    def rank(item):
        text = item[1].lower()
        return (0 if ("arduino" in text or "ch340" in text or "usb" in text) else 1, item[0])
    return sorted(ports, key=rank)
