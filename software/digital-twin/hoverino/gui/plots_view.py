"""Live plots: height and reference (with the twin), PWM, and the three terms of the PID."""
from __future__ import annotations

import numpy as np
import pyqtgraph as pg
from PySide6.QtCore import Qt

from .strings import Words
from .theme import LIGHT, Theme

WINDOW_S = 30.0           # seconds on screen
LEGEND_S = 5.0            # empty time kept on the right, where the legends sit, clear of the newest data


class PlotsView(pg.GraphicsLayoutWidget):
    def __init__(self, parent=None):
        super().__init__(parent)
        self.theme: Theme = LIGHT
        self.words = Words("it")
        self.show_twin = True         # false: no twin curves and no twin entries in the legends
        self.ci.layout.setSpacing(6)
        self.p_height = self.addPlot(row=0, col=0)
        self.p_pwm = self.addPlot(row=1, col=0)
        self.p_terms = self.addPlot(row=2, col=0)
        self.ci.layout.setRowStretchFactor(0, 5)
        self.ci.layout.setRowStretchFactor(1, 3)
        self.ci.layout.setRowStretchFactor(2, 3)
        for plot in (self.p_height, self.p_pwm, self.p_terms):
            plot.showGrid(x=True, y=True, alpha=0.25)
            plot.setMouseEnabled(x=False, y=False)
            plot.hideButtons()
            plot.setMenuEnabled(False)
            plot.addLegend(offset=(-8, 8), labelTextSize="10pt")
        self.p_terms.legend.setColumnCount(3)       # P, I and D side by side: the plot is short
        self.p_pwm.setXLink(self.p_height)
        self.p_terms.setXLink(self.p_height)
        self.p_height.setYRange(0, 480, padding=0)
        self.p_pwm.setYRange(0, 255, padding=0.02)
        self.c_ref = self.p_height.plot()
        self.c_twin = self.p_height.plot()
        self.c_height = self.p_height.plot()
        self.c_twin_pwm = self.p_pwm.plot()
        self.c_pwm = self.p_pwm.plot()
        self.c_terms = [self.p_terms.plot() for _ in range(3)]
        self.apply_style()

    def apply_style(self) -> None:
        t, tr = self.theme, self.words
        self.setBackground(t.surface)
        axis_pen = pg.mkPen(t.text_muted)
        for plot, label in ((self.p_height, tr("height")), (self.p_pwm, tr("pwm_axis")), (self.p_terms, tr("terms_axis"))):
            for name in ("left", "bottom"):
                axis = plot.getAxis(name)
                axis.setPen(axis_pen)
                axis.setTextPen(pg.mkPen(t.text))
            plot.setLabel("left", label, color=t.text)
            plot.legend.setLabelTextColor(t.text)
            plot.legend.setBrush(pg.mkBrush(pg.mkColor(t.surface)))
            plot.legend.setPen(pg.mkPen(t.border))
            plot.legend.clear()
        self.p_terms.setLabel("bottom", tr("time"), color=t.text)
        self.c_height.setPen(pg.mkPen(t.height, width=3))
        self.c_ref.setPen(pg.mkPen(t.reference, width=2, style=Qt.DashLine))
        self.c_twin.setPen(pg.mkPen(t.twin, width=2, style=Qt.DashLine))
        self.c_pwm.setPen(pg.mkPen(t.command, width=2))
        self.c_twin_pwm.setPen(pg.mkPen(t.twin, width=1.5, style=Qt.DashLine))
        self.p_height.legend.addItem(self.c_height, tr("leg_height"))
        self.p_height.legend.addItem(self.c_ref, tr("leg_reference"))
        self.p_pwm.legend.addItem(self.c_pwm, tr("leg_pwm"))
        if self.show_twin:
            self.p_height.legend.addItem(self.c_twin, tr("leg_twin"))
            self.p_pwm.legend.addItem(self.c_twin_pwm, tr("leg_twin"))
        self.c_twin.setVisible(self.show_twin)
        self.c_twin_pwm.setVisible(self.show_twin)
        for curve, colour, name in zip(self.c_terms, t.terms, ("P", "I", "D")):
            curve.setPen(pg.mkPen(colour, width=2))
            self.p_terms.legend.addItem(curve, name)

    def show_rows(self, rows) -> None:
        """Draws the rows of the console's history (the newest last)."""
        if not rows:
            for curve in (self.c_height, self.c_ref, self.c_twin, self.c_pwm, self.c_twin_pwm, *self.c_terms):
                curve.setData([], [])
            return
        t_end = rows[-1].t_s
        first = len(rows) - 1
        while first > 0 and rows[first - 1].t_s >= t_end - WINDOW_S - 1.0:
            first -= 1
        view = [rows[k] for k in range(first, len(rows))]
        t = np.fromiter((r.t_s for r in view), float, len(view))
        s = [r.sample for r in view]
        valid = np.fromiter((x.status != 2 for x in s), bool, len(s))
        h = np.fromiter((x.h_mm for x in s), float, len(s))
        h[~valid] = np.nan                                   # a gap where the reading was invalid
        running = np.fromiter((x.running for x in s), bool, len(s))
        ref = np.fromiter((x.ref_mm for x in s), float, len(s))
        ref[~(running & np.fromiter((x.mode != "C" for x in s), bool, len(s)))] = np.nan
        self.c_height.setData(t, h, connect="finite")
        self.c_ref.setData(t, ref, connect="finite")
        self.c_pwm.setData(t, np.fromiter((x.pwm for x in s), float, len(s)))
        twin_h = np.array([np.nan if r.twin_h_mm is None else r.twin_h_mm for r in view], float)
        twin_pwm = np.array([np.nan if r.twin_pwm is None else r.twin_pwm for r in view], float)
        self.c_twin.setData(t, twin_h, connect="finite")
        self.c_twin_pwm.setData(t, twin_pwm, connect="finite")
        for curve, key in zip(self.c_terms, ("p", "i", "d")):
            curve.setData(t, np.fromiter((getattr(x, key) for x in s), float, len(s)))
        self.p_height.setXRange(max(t_end - WINDOW_S, 0.0), max(t_end, WINDOW_S) + LEGEND_S, padding=0)
