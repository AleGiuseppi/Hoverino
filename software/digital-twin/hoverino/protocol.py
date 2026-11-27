"""The text protocol of the Hoverino firmware, seen from the PC.

Lines from the board: data (``D,...`` every 50 ms), events (``E,...``) and information (``# ...``).
Lines to the board: one short command each. See firmware/README.md, "Serial protocol".
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Optional

MODES = ("C", "I", "N")           # PC, on-board PID, network
STATUS_VALID, STATUS_STALE, STATUS_INVALID = 0, 1, 2
FAULTS = ("none", "freeze", "offset", "spikes", "dropout")


@dataclass(frozen=True)
class Sample:
    """One data line."""
    t_ms: int
    mode: str        # "C", "I" or "N"
    running: bool
    h_mm: int        # height used by the controller (after a software fault, if any)
    h_raw_mm: int    # height as measured
    status: int      # 0 valid, 1 no new sample in this period, 2 invalid
    pwm: int
    ref_mm: int
    fault: int
    p: int
    i: int
    d: int


@dataclass(frozen=True)
class Event:
    t_ms: int
    name: str        # START, STOP, NEXT, ALARM, MODE, FAULT
    arg: str = ""


@dataclass(frozen=True)
class Info:
    """What the reply to '?' says. A field is None if its line has not arrived."""
    version: Optional[str] = None
    mode: Optional[str] = None
    running: Optional[bool] = None
    ref_mm: Optional[int] = None
    kp: Optional[float] = None
    ki: Optional[float] = None
    kd: Optional[float] = None
    antiwindup: Optional[bool] = None
    fault: Optional[int] = None
    alarm: Optional[int] = None
    sensor_present: Optional[bool] = None
    max_period_ms: Optional[int] = None
    overruns: Optional[int] = None


def parse_sample(line: str) -> Optional[Sample]:
    """A Sample for a well-formed data line, None for anything else."""
    f = line.strip().split(",")
    if len(f) != 13 or f[0] != "D" or f[2] not in MODES or f[3] not in ("S", "R"):
        return None
    try:
        n = [int(x) for x in (f[1], f[4], f[5], f[6], f[7], f[8], f[9], f[10], f[11], f[12])]
    except ValueError:
        return None
    if n[3] not in (0, 1, 2) or not 0 <= n[4] <= 255:
        return None
    return Sample(t_ms=n[0], mode=f[2], running=f[3] == "R", h_mm=n[1], h_raw_mm=n[2], status=n[3],
                  pwm=n[4], ref_mm=n[5], fault=n[6], p=n[7], i=n[8], d=n[9])


def parse_event(line: str) -> Optional[Event]:
    f = line.strip().split(",")
    if len(f) < 3 or f[0] != "E":
        return None
    try:
        t = int(f[1])
    except ValueError:
        return None
    return Event(t_ms=t, name=f[2], arg=",".join(f[3:]))


def parse_info(line: str, known: Info = Info()) -> Info:
    """Adds what an information line says to ``known``. Other lines leave it unchanged."""
    text = line.strip()
    if not text.startswith("#"):
        return known
    words = text[1:].split()
    values = dict(known.__dict__)
    if words[:2] == ["Hoverino", "firmware"] and len(words) >= 3:
        values["version"] = words[2]
    for word in words:
        key, sep, value = word.partition("=")
        if not sep:
            continue
        try:
            if key == "mode" and value in MODES:
                values["mode"] = value
            elif key == "state":
                values["running"] = value == "R"
            elif key == "ref":
                values["ref_mm"] = int(value)
            elif key in ("kp", "ki", "kd"):
                values[key] = float(value)
            elif key == "aw":
                values["antiwindup"] = value == "1"
            elif key in ("fault", "alarm", "overruns", "max_period_ms"):
                values[key] = int(value)
            elif key == "sensor":
                values["sensor_present"] = value == "present"
        except ValueError:
            pass
    return Info(**values)


# Commands. Each returns the line to send, without the newline.

def cmd_start() -> str:
    return "S"


def cmd_stop() -> str:
    return "X"


def cmd_query() -> str:
    return "?"


def cmd_mode(mode: str) -> str:
    if mode not in MODES:
        raise ValueError(f"unknown mode {mode!r}")
    return f"M {mode}"


def cmd_reference(ref_mm: float) -> str:
    return f"R {int(round(min(max(ref_mm, 0), 500)))}"


def cmd_gains(kp: float, ki: float, kd: float) -> str:
    def one(g: float) -> str:
        return f"{min(max(g, 0.0), 10.0):.3f}"
    return f"G {one(kp)} {one(ki)} {one(kd)}"


def cmd_antiwindup(on: bool) -> str:
    return f"A {1 if on else 0}"


def cmd_fault(fault: int) -> str:
    if not 0 <= fault < len(FAULTS):
        raise ValueError(f"unknown fault {fault}")
    return f"F {fault}"


def cmd_scenario(scenario: int) -> str:
    """Starts scenario 1..3 of the firmware; 0 leaves the one in progress."""
    if not 0 <= scenario <= 3:
        raise ValueError(f"unknown scenario {scenario}")
    return f"N {scenario}"


def cmd_scenario_next() -> str:
    return "N"


def cmd_pwm(pwm: float) -> str:
    return f"U {int(round(min(max(pwm, 0), 255)))}"
