"""The console without its window: link, commands, history, twin and recording.

The window calls ``poll()`` a few times per period and draws what ``history`` holds.
"""
from __future__ import annotations

import csv
import time
from collections import deque
from dataclasses import dataclass
from datetime import datetime
from pathlib import Path
from typing import Callable, Optional

from . import protocol as P
from .twin import SimulatedHoverino

HISTORY_SAMPLES = 20 * 180        # three minutes at 20 Hz
QUERY_EVERY_S = 2.0               # the reply carries gains and anti-windup, which the data lines do not
PWM_EVERY_S = 0.1                 # PC mode: the firmware stops after 500 ms without a PWM command

COLUMNS = ("t_s", "mode", "running", "h_mm", "h_raw_mm", "status", "pwm", "ref_mm", "fault", "p", "i", "d",
           "twin_h_mm", "twin_pwm")


@dataclass(frozen=True)
class Row:
    """One period: what the board said and, if the twin is running beside it, what the twin did."""
    t_s: float
    sample: P.Sample
    twin_h_mm: Optional[float] = None
    twin_pwm: Optional[int] = None


class Recorder:
    """Writes the rows of a run to a CSV file, with the settings in comment lines at the top."""

    def __init__(self):
        self._file = None
        self._writer = None
        self.path: Optional[Path] = None

    @property
    def active(self) -> bool:
        return self._file is not None

    def start(self, folder: Path, meta: dict, now: Optional[datetime] = None) -> Path:
        self.stop()
        folder = Path(folder)
        folder.mkdir(parents=True, exist_ok=True)
        self.path = folder / f"{(now or datetime.now()):%Y-%m-%d_%H%M%S}_hoverino.csv"
        self._file = open(self.path, "w", newline="", encoding="utf-8")
        for key, value in meta.items():
            self._file.write(f"# {key}: {value}\n")
        self._writer = csv.writer(self._file)
        self._writer.writerow(COLUMNS)
        return self.path

    def add(self, row: Row) -> None:
        if self._writer is None:
            return
        s = row.sample
        self._writer.writerow([f"{row.t_s:.3f}", s.mode, int(s.running), s.h_mm, s.h_raw_mm, s.status, s.pwm,
                               s.ref_mm, s.fault, s.p, s.i, s.d,
                               "" if row.twin_h_mm is None else f"{row.twin_h_mm:.1f}",
                               "" if row.twin_pwm is None else row.twin_pwm])

    def stop(self) -> None:
        if self._file is not None:
            self._file.close()
        self._file = self._writer = None


class Console:
    def __init__(self, clock: Callable[[], float] = time.monotonic):
        self._clock = clock
        self.link = None
        self.twin: Optional[SimulatedHoverino] = None
        self.twin_enabled = True
        self.history: deque[Row] = deque(maxlen=HISTORY_SAMPLES)
        self.events: deque[P.Event] = deque(maxlen=200)
        self.messages: deque[str] = deque(maxlen=200)      # '#' lines that are not part of a query reply
        self.info = P.Info()
        self.recorder = Recorder()
        self.manual_pwm = 0
        self.scenario = 0                 # scenario in progress on the board (0 = none) and its step, from 1
        self.scenario_step = 0
        self._t0_ms: Optional[int] = None
        self._last_t_ms: Optional[int] = None
        self._last_query = self._last_pwm = self._last_data = self._connected_at = 0.0

    # --- link ---------------------------------------------------------------------------------

    @property
    def connected(self) -> bool:
        return self.link is not None

    @property
    def last(self) -> Optional[Row]:
        return self.history[-1] if self.history else None

    def connect(self, link) -> None:
        self.disconnect()
        link.open()
        self.link = link
        self.history.clear()
        self.info = P.Info()
        self._t0_ms = self._last_t_ms = None
        self.manual_pwm = 0
        self.scenario = self.scenario_step = 0
        # A twin beside the simulated board would be the same model twice: only beside the real one.
        self.twin = None if getattr(link, "is_simulated", False) else SimulatedHoverino(noise=False)
        now = self._clock()
        self._last_query = now - QUERY_EVERY_S + 0.3       # first query shortly after the link is up
        self._last_pwm = self._last_data = self._connected_at = now

    def disconnect(self) -> None:
        """Stops the blower, then closes the link and any recording."""
        if self.link is not None:
            try:
                self.link.write(P.cmd_stop())
                self.link.close()
            except Exception:                              # the port may already be gone
                pass
        self.link = None
        self.twin = None
        self.recorder.stop()

    def seconds_without_data(self) -> float:
        return self._clock() - self._last_data if self.connected else 0.0

    # --- commands -----------------------------------------------------------------------------

    def send(self, line: str) -> None:
        if self.link is not None:
            self.link.write(line)

    def start(self) -> None:
        self.manual_pwm = 0
        self.send(P.cmd_start())

    def stop(self) -> None:
        self.manual_pwm = 0
        self.send(P.cmd_stop())

    def set_mode(self, mode: str) -> None:
        self.manual_pwm = 0
        self.send(P.cmd_mode(mode))

    def set_reference(self, ref_mm: float) -> None:
        self.send(P.cmd_reference(ref_mm))

    def set_gains(self, kp: float, ki: float, kd: float) -> None:
        self.send(P.cmd_gains(kp, ki, kd))
        self._ask_soon()

    def set_antiwindup(self, on: bool) -> None:
        self.send(P.cmd_antiwindup(on))
        self._ask_soon()

    def set_fault(self, fault: int) -> None:
        self.send(P.cmd_fault(fault))

    def start_scenario(self, scenario: int) -> None:
        """Scenario 1..3 of the firmware; 0 leaves the one in progress."""
        self.send(P.cmd_scenario(scenario))

    def next_scenario_step(self) -> None:
        if self.scenario:
            self.send(P.cmd_scenario_next())

    def set_manual_pwm(self, pwm: int) -> None:
        self.manual_pwm = int(min(max(pwm, 0), 255))

    def _ask_soon(self) -> None:
        self._last_query = self._clock() - QUERY_EVERY_S + 0.15

    # --- one turn of the loop -----------------------------------------------------------------

    def poll(self) -> list[Row]:
        """Reads the link, updates history and twin, sends what must be sent in time. Returns the new rows."""
        if self.link is None:
            return []
        now = self._clock()
        new_rows = []
        for line in self.link.poll():
            sample = P.parse_sample(line)
            if sample is not None:
                new_rows.append(self._on_sample(sample))
                self._last_data = now
                continue
            event = P.parse_event(line)
            if event is not None:
                self.events.append(event)
                if event.name == "SCN":                    # a scenario step changed the gains on the board
                    self._ask_soon()
                    code = int(event.arg) if event.arg.isdigit() else 0
                    self.scenario, self.scenario_step = code // 10, code % 10
            elif line.startswith("#"):
                before = self.info
                self.info = P.parse_info(line, self.info)
                # Not in the first second: opening the port puts a stray byte on the line, and the
                # board answers it with an error that means nothing.
                if (self.info == before and "=" not in line and "Hoverino firmware" not in line
                        and now - self._connected_at >= 1.0):
                    self.messages.append(line[1:].strip())
        last = self.last
        if last and last.sample.running and last.sample.mode == "C" and now - self._last_pwm >= PWM_EVERY_S:
            self.send(P.cmd_pwm(self.manual_pwm))
            self._last_pwm = now
        if now - self._last_query >= QUERY_EVERY_S:
            self.send(P.cmd_query())
            self._last_query = now
        return new_rows

    def _on_sample(self, s: P.Sample) -> Row:
        if self._last_t_ms is not None and s.t_ms < self._last_t_ms:      # the board restarted
            self.history.clear()
            self._t0_ms = None
        if self._t0_ms is None:
            self._t0_ms = s.t_ms
        self._last_t_ms = s.t_ms
        twin_h = twin_pwm = None
        if self.twin is not None and self.twin_enabled:
            twin_h, twin_pwm = self._step_twin(s)
        row = Row((s.t_ms - self._t0_ms) / 1000.0, s, twin_h, twin_pwm)
        self.history.append(row)
        self.recorder.add(row)
        return row

    def _step_twin(self, s: P.Sample) -> tuple[float, int]:
        """The twin gets the settings of the real board, never its measurements."""
        twin = self.twin
        if twin.mode != s.mode and s.mode in ("C", "I"):
            twin.write(P.cmd_mode(s.mode))
        twin.ref_mm = s.ref_mm
        twin.fault = s.fault
        if None not in (self.info.kp, self.info.ki, self.info.kd):
            twin.kp, twin.ki, twin.kd = self.info.kp, self.info.ki, self.info.kd
        if self.info.antiwindup is not None:
            twin.antiwindup = self.info.antiwindup
        if s.running and not twin.running:
            twin.start()
        elif not s.running and twin.running:
            twin.stop()
        if s.mode == "C" and s.running:
            twin.write(P.cmd_pwm(s.pwm))                  # PC mode: the same PWM, in open loop
        twin.step()
        return twin.model.h, twin.pwm

    # --- recording ----------------------------------------------------------------------------

    def start_recording(self, folder: Path) -> Path:
        i = self.info
        meta = {"source": getattr(self.link, "name", "?"), "firmware": i.version, "kp": i.kp, "ki": i.ki,
                "kd": i.kd, "antiwindup": i.antiwindup, "twin": "on" if (self.twin and self.twin_enabled) else "off"}
        return self.recorder.start(folder, meta)

    def stop_recording(self) -> None:
        self.recorder.stop()
