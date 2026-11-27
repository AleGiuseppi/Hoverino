"""The digital twin: a model of the ball in the tube, and a Hoverino simulated around it.

``TwinModel`` is the physics: PWM in, height out. ``SimulatedHoverino`` adds what the firmware does
(the PID of pid.cpp, modes, start and stop, the PC watchdog, the text protocol), so that it can
stand in for the board, or run beside it as its twin.

The parameters are provisional: fitted to the first runs on the prototype, of 20/11/2026.
"""
from __future__ import annotations

import json
import math
import random
from collections import deque
from dataclasses import asdict, dataclass, fields
from pathlib import Path
from typing import Optional

from . import protocol as P

TS = 0.05                 # control period of the firmware, s
G_MM = 9810.0             # gravity, mm/s^2
PARAMS_FILE = Path(__file__).with_name("twin_params.json")


@dataclass
class TwinParams:
    tau_blower: float = 0.30      # s: the air speed follows the PWM with this lag
    k_air: float = 6.0            # mm/s of air speed per PWM count above the dead zone
    pwm_dead: float = 46.0        # PWM below which the blower moves no air
    v_terminal: float = 300.0     # mm/s: air speed that holds the ball still, far from the seat
    seat_loss: float = 0.2        # fraction of the air speed lost with the ball in its seat...
    seat_height: float = 15.0     # ...fading with this height constant, mm
    height_gain: float = 0.0      # relative change of the air speed per mm of height
    delay_samples: int = 1        # periods between a PWM value and its effect
    h_max: float = 460.0          # mm: the ball touches the cap
    noise_mm: float = 1.6         # standard deviation of the sensor noise

    @classmethod
    def load(cls, path: Path = PARAMS_FILE) -> "TwinParams":
        """The fitted parameters, or the defaults if the file is missing or broken."""
        try:
            data = json.loads(Path(path).read_text(encoding="utf-8"))
            known = {f.name for f in fields(cls)}
            return cls(**{k: v for k, v in data.items() if k in known})
        except (OSError, ValueError, TypeError):
            return cls()

    def save(self, path: Path = PARAMS_FILE) -> None:
        Path(path).write_text(json.dumps(asdict(self), indent=2) + "\n", encoding="utf-8")

    def hover_pwm(self, h_mm: float = 200.0) -> float:
        """PWM that holds the ball still at this height."""
        air = 1.0 - self.seat_loss * math.exp(-max(h_mm, 0.0) / self.seat_height)
        air *= 1.0 + self.height_gain * h_mm
        return self.pwm_dead + self.v_terminal / (self.k_air * air)


# The scenarios of the firmware (src/scenario.cpp): reference, then the gains of each step.
SCENARIOS = {
    1: (400, ((0.30, 0.0, 0.0), (0.40, 0.0, 0.0), (0.50, 0.0, 0.0), (0.60, 0.0, 0.0))),
    2: (300, ((0.30, 0.00, 0.0), (0.30, 0.03, 0.0), (0.30, 0.05, 0.0), (0.30, 0.15, 0.0))),
    3: (300, ((0.50, 0.20, 0.00), (0.50, 0.20, 0.06), (0.50, 0.20, 0.20), (0.50, 0.20, 0.80))),
}


class TwinModel:
    """Ball in the tube. State: height (mm), speed (mm/s), air speed at the blower (mm/s)."""

    SUBSTEPS = 10

    def __init__(self, params: Optional[TwinParams] = None):
        self.p = params or TwinParams()
        self.reset()

    def reset(self, h_mm: float = 0.0, pwm: float = 0.0) -> None:
        """Ball still at this height, with the blower settled at this PWM."""
        self.h = float(h_mm)
        self.v = 0.0
        self.air = self.p.k_air * max(pwm - self.p.pwm_dead, 0.0)
        self._queue = deque([float(pwm)] * max(int(self.p.delay_samples), 0))

    def step(self, pwm: float, dt: float = TS) -> float:
        """Advances one control period with this PWM. Returns the height."""
        p = self.p
        self._queue.append(float(pwm))
        applied = self._queue.popleft()
        target = p.k_air * max(applied - p.pwm_dead, 0.0)
        sub = dt / self.SUBSTEPS
        for _ in range(self.SUBSTEPS):
            self.air += (target - self.air) * sub / p.tau_blower
            local = self.air * (1.0 - p.seat_loss * math.exp(-self.h / p.seat_height)) * (1.0 + p.height_gain * self.h)
            rel = local - self.v
            self.v += G_MM * (rel * abs(rel) / (p.v_terminal * p.v_terminal) - 1.0) * sub
            self.h += self.v * sub
            if self.h <= 0.0:                 # resting in the seat
                self.h = 0.0
                self.v = max(self.v, 0.0)
            elif self.h >= p.h_max:           # against the cap
                self.h = p.h_max
                self.v = min(self.v, 0.0)
        return self.h


class Pid:
    """The PID of the firmware (src/pid.cpp): derivative on the measurement, conditional integration."""

    def __init__(self):
        self.reset(0.0)

    def reset(self, h_mm: float) -> None:
        self.p = self.i = self.d = 0.0
        self._last_h = h_mm

    def update(self, ref_mm: float, h_mm: float, kp: float, ki: float, kd: float, antiwindup: bool,
               dt: float = TS) -> float:
        e = ref_mm - h_mm
        di = ki * e * dt
        self.i += di
        self.p = kp * e
        self.d = -kd * (h_mm - self._last_h) / dt
        self._last_h = h_mm
        u = self.p + self.i + self.d
        if antiwindup and (u < 0 or u > 255):
            self.i -= di
        self.i = min(max(self.i, -10000.0), 10000.0)
        return min(max(u, 0.0), 255.0)


class SimulatedHoverino:
    """The firmware and the levitator in one object, speaking the serial protocol.

    ``write(line)`` takes a command; ``step()`` advances one 50 ms period and returns the lines the
    board would have sent in it.
    """

    VERSION = "sim"
    PC_WATCHDOG_MS = 500
    REST_MM, REST_PERIODS, REST_TIMEOUT_MS = 15, 10, 6000     # scenarios: config.h of the firmware
    REF_MIN, REF_MAX = 0, 500

    def __init__(self, params: Optional[TwinParams] = None, noise: bool = True, seed: int = 1):
        self.model = TwinModel(params or TwinParams.load())
        self.pid = Pid()
        self.noise = noise
        self._rng = random.Random(seed)
        self.t_ms = 0
        self.mode = "I"
        self.running = False
        self.ref_mm = 300
        self.kp, self.ki, self.kd = 0.5, 0.2, 0.2
        self.antiwindup = True
        self.fault = 0
        self.alarm = 0                # 0 none, 1 sensor lost, 2 PC lost
        self.scenario = 0             # 1..3 while a scenario is in progress
        self.scenario_step = 0
        self._ref_before_scenario = 300
        self._restart = False         # scenario: start again when the ball has come to rest
        self._rest_count = 0
        self._restart_since = 0
        self.pwm = 0
        self._pc_pwm = 0
        self._last_u_ms = 0
        self._frozen_h = 0
        self._out: list[str] = []

    # --- commands ---------------------------------------------------------------------------

    def write(self, line: str) -> None:
        words = line.strip().split()
        if not words:
            return
        try:
            self._command(words)
        except (ValueError, IndexError):
            self._out.append(f"# ERR {line.strip()}")

    def _command(self, w: list[str]) -> None:
        c = w[0]
        if c == "?" and len(w) == 1:
            kp, ki, kd = self.gains
            self._out += [
                f"# Hoverino firmware {self.VERSION}",
                f"# mode={self.mode} state={'R' if self.running else 'S'} ref={self.ref_mm}"
                f" kp={kp:.3f} ki={ki:.3f} kd={kd:.3f} aw={int(self.antiwindup)}"
                f" fault={self.fault} alarm={self.alarm}",
                f"# sensor=present h_raw={int(round(self.model.h))} max_period_ms=0 overruns=0",
            ]
        elif c == "S" and len(w) == 1:
            self.start()
        elif c == "X" and len(w) == 1:
            self.stop()
        elif c == "N" and len(w) == 1:
            if not self.scenario:
                raise ValueError
            self.scenario_step = (self.scenario_step + 1) % len(SCENARIOS[self.scenario][1])
            self._event(f"SCN,{self.scenario * 10 + self.scenario_step + 1}")
            if self.running:                              # every step starts from rest
                self.stop()
                self._restart, self._rest_count, self._restart_since = True, 0, self.t_ms
        elif c == "N" and len(w) == 2 and 0 <= int(w[1]) <= len(SCENARIOS):
            if int(w[1]) == 0:
                self._leave_scenario()
            else:
                self.stop()                               # a scenario starts from rest
                if self.mode != "I":
                    self.mode = "I"
                    self._event("MODE,I")
                if not self.scenario:
                    self._ref_before_scenario = self.ref_mm
                self.scenario, self.scenario_step = int(w[1]), 0
                self.ref_mm = SCENARIOS[self.scenario][0]
                self._event(f"SCN,{self.scenario * 10 + 1}")
        elif c == "M" and len(w) == 2 and w[1] in ("C", "I"):
            self._leave_scenario()
            if w[1] != self.mode:
                self.stop()
                self.mode = w[1]
                self._event(f"MODE,{self.mode}")
        elif c == "R" and len(w) == 2 and self.REF_MIN <= int(w[1]) <= self.REF_MAX:
            self.ref_mm = int(w[1])
        elif c == "G" and len(w) == 4:
            gains = [float(x) for x in w[1:]]
            if any(not 0.0 <= g <= 10.0 for g in gains):
                raise ValueError
            self._leave_scenario()
            self.kp, self.ki, self.kd = gains
        elif c == "A" and len(w) == 2 and w[1] in ("0", "1"):
            self.antiwindup = w[1] == "1"
        elif c == "F" and len(w) == 2 and 0 <= int(w[1]) < len(P.FAULTS):
            self.fault = int(w[1])
            self._frozen_h = int(round(self.model.h))
            self._event(f"FAULT,{self.fault}")
        elif c == "U" and len(w) == 2 and 0 <= int(w[1]) <= 255 and self.mode == "C":
            self._pc_pwm = int(w[1])
            self._last_u_ms = self.t_ms
        else:
            raise ValueError

    @property
    def gains(self) -> tuple:
        """The gains in use: those of the scenario step, or the settings."""
        if self.scenario:
            return SCENARIOS[self.scenario][1][self.scenario_step]
        return (self.kp, self.ki, self.kd)

    def _leave_scenario(self) -> None:
        self._restart = False
        if self.scenario:
            self.scenario = self.scenario_step = 0
            self.ref_mm = self._ref_before_scenario
            self._event("SCN,0")

    def start(self) -> None:
        if self.running:
            return
        self.running = True
        self._restart = False
        self.alarm = 0
        self._pc_pwm = 0
        self._last_u_ms = self.t_ms
        self.pid.reset(self.model.h)
        self._event("START")

    def stop(self, alarm: int = 0) -> None:
        if alarm:
            self.alarm = alarm
            self._event("ALARM,PC" if alarm == 2 else "ALARM,SENSOR")
        if self.running:
            self.running = False
            self._event("STOP")
        self.pwm = 0
        self._restart = False

    def _event(self, text: str) -> None:
        self._out.append(f"E,{self.t_ms},{text}")

    # --- one period --------------------------------------------------------------------------

    def step(self) -> list[str]:
        self.t_ms += int(TS * 1000)
        raw = self.model.h + (self._rng.gauss(0.0, self.model.p.noise_mm) if self.noise else 0.0)
        h_raw = int(round(max(raw, 0.0)))
        h, status = self._apply_fault(h_raw)

        if self._restart:                                 # as App::period() in the firmware
            if self.alarm or self.t_ms - self._restart_since >= self.REST_TIMEOUT_MS:
                self._restart = False
            elif status == P.STATUS_VALID and h <= self.REST_MM:
                self._rest_count += 1
                if self._rest_count >= self.REST_PERIODS:
                    self.start()
            else:
                self._rest_count = 0
        if self.running and self.mode == "C" and self.t_ms - self._last_u_ms > self.PC_WATCHDOG_MS:
            self.stop(alarm=2)
        if not self.running:
            self.pwm = 0
        elif self.mode == "C":
            self.pwm = self._pc_pwm
        elif status == P.STATUS_INVALID:
            self.pwm = int(self.pwm)          # holds the last value while the reading is invalid
        else:
            self.pwm = int(self.pid.update(self.ref_mm, h, *self.gains, self.antiwindup))
        self.model.step(self.pwm)

        pid = self.pid if (self.running and self.mode == "I") else None
        terms = [int(round(min(max(x, -999), 999))) for x in ((pid.p, pid.i, pid.d) if pid else (0, 0, 0))]
        self._out.append(f"D,{self.t_ms},{self.mode},{'R' if self.running else 'S'},{h},{h_raw},{status},"
                         f"{self.pwm},{self.ref_mm},{self.fault},{terms[0]},{terms[1]},{terms[2]}")
        out, self._out = self._out, []
        return out

    def _apply_fault(self, h_raw: int) -> tuple[int, int]:
        if self.fault == 1:                                   # freeze
            return self._frozen_h, P.STATUS_VALID
        if self.fault == 2:                                   # offset
            return h_raw + 50, P.STATUS_VALID
        if self.fault == 3 and self._rng.random() < 0.10:     # spikes
            return max(h_raw + self._rng.choice((-150, 150)), 0), P.STATUS_VALID
        if self.fault == 4:                                   # dropout
            return h_raw, P.STATUS_INVALID
        return h_raw, P.STATUS_VALID
