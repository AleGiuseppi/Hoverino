"""The levitator drawn on screen: tube, ball, twin, reference, blower and the numbers in large type."""
from __future__ import annotations

from typing import Optional

from PySide6.QtCore import QPointF, QRectF, Qt
from PySide6.QtGui import QColor, QFont, QLinearGradient, QPainter, QPen
from PySide6.QtWidgets import QWidget

from .strings import Words
from .theme import LIGHT, Theme

H_TOP_MM = 480.0          # height shown at the top of the tube (the sensor is just above)
BALL_MM = 40.0


class TubeView(QWidget):
    def __init__(self, parent=None):
        super().__init__(parent)
        self.theme: Theme = LIGHT
        self.words = Words("it")
        self.h_mm: Optional[float] = None
        self.ref_mm: Optional[float] = None
        self.twin_mm: Optional[float] = None
        self.pwm = 0
        self.running = False
        self.valid = True
        self.mode = "I"
        self._angle = 0.0
        self.setMinimumSize(300, 480)

    def set_state(self, h_mm, ref_mm, pwm, running, valid, mode, twin_mm=None) -> None:
        self.h_mm, self.ref_mm, self.pwm, self.running = h_mm, ref_mm, pwm, running
        self.valid, self.mode, self.twin_mm = valid, mode, twin_mm
        self.update()

    def clear(self) -> None:
        self.h_mm = self.ref_mm = self.twin_mm = None
        self.pwm, self.running, self.valid = 0, False, True
        self.update()

    def advance(self, seconds: float) -> None:
        """Turns the blower: up to about three turns per second at full PWM."""
        self._angle = (self._angle + 360.0 * 3.0 * (self.pwm / 255.0) * seconds) % 360.0
        if self.pwm:
            self.update()

    # --- geometry ------------------------------------------------------------------------------

    def _layout(self):
        w, h = self.width(), self.height()
        top, bottom = 158.0, h - 104.0             # y of H_TOP_MM and of 0 mm
        scale = (bottom - top) / H_TOP_MM          # px per mm
        ball = max(BALL_MM * scale, 16.0)
        tube_w = ball * 1.18
        cx = w * 0.52
        return top, bottom, scale, ball, tube_w, cx

    def y_of(self, h_mm: float) -> float:
        top, bottom, scale, ball, _, _ = self._layout()
        return bottom - h_mm * scale - ball / 2    # centre of a ball resting at this height

    # --- painting ------------------------------------------------------------------------------

    def paintEvent(self, _event) -> None:
        t, tr = self.theme, self.words
        p = QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        p.fillRect(self.rect(), t.qcolor("surface"))
        top, bottom, scale, ball, tube_w, cx = self._layout()
        left, right = cx - tube_w / 2, cx + tube_w / 2

        # numbers in large type, one per line
        big = QFont(self.font())
        big.setPointSizeF(20)
        big.setBold(True)
        small = QFont(self.font())
        small.setPointSizeF(10.5)
        width = self.width() - 28
        p.setFont(big)
        p.setPen(t.qcolor("height") if self.valid else t.qcolor("invalid"))
        h_text = "h   ---" if (self.h_mm is None or not self.valid) else f"h   {self.h_mm:.0f} mm"
        p.drawText(QRectF(14, 6, width, 34), Qt.AlignLeft | Qt.AlignVCenter, h_text)
        p.setPen(t.qcolor("reference"))
        r_text = "r   ---" if self.ref_mm is None else f"r   {self.ref_mm:.0f} mm"
        p.drawText(QRectF(14, 40, width, 34), Qt.AlignLeft | Qt.AlignVCenter, r_text)
        p.setPen(t.qcolor("text"))
        p.drawText(QRectF(14, 74, width, 34), Qt.AlignLeft | Qt.AlignVCenter, f"PWM   {self.pwm}")
        p.setFont(small)
        badge = QRectF(self.width() - 14 - 112, 10, 112, 26)
        p.setPen(Qt.NoPen)
        p.setBrush(t.qcolor("btn_start") if self.running else t.qcolor("surface_alt"))
        p.drawRoundedRect(badge, 6, 6)
        p.setPen(QColor("#ffffff") if self.running else t.qcolor("text_muted"))
        p.drawText(badge, Qt.AlignCenter, tr("running") if self.running else tr("stopped"))
        if not self.valid:
            p.setPen(t.qcolor("btn_stop"))
            p.drawText(QRectF(self.width() - 14 - 170, 44, 170, 26), Qt.AlignRight | Qt.AlignVCenter, tr("invalid"))

        # scale
        p.setFont(small)
        # The ticks mark where the centre of the ball is at that height, so that the ball reads on
        # the scale the same value as the number above.
        for mm in range(0, int(H_TOP_MM) - 49, 50):
            y = bottom - mm * scale - ball / 2
            p.setPen(QPen(t.qcolor("grid"), 1))
            p.drawLine(QPointF(left - 34, y), QPointF(left - 6, y))
            p.setPen(t.qcolor("text_muted"))
            p.drawText(QRectF(left - 96, y - 10, 58, 20), Qt.AlignRight | Qt.AlignVCenter, str(mm))

        # tube
        air = QLinearGradient(left, 0, right, 0)
        air.setColorAt(0.0, t.qcolor("glass", 70))
        air.setColorAt(0.5, t.qcolor("air"))
        air.setColorAt(1.0, t.qcolor("glass", 70))
        p.setPen(Qt.NoPen)
        p.setBrush(air)
        p.drawRect(QRectF(left, top - 12, tube_w, bottom - top + 12))
        p.setPen(QPen(t.qcolor("glass"), 2.5))
        p.drawLine(QPointF(left, top - 12), QPointF(left, bottom))
        p.drawLine(QPointF(right, top - 12), QPointF(right, bottom))

        # sensor cap
        p.setPen(Qt.NoPen)
        p.setBrush(t.qcolor("base"))
        p.drawRoundedRect(QRectF(left - 8, top - 30, tube_w + 16, 18), 4, 4)
        p.setPen(t.qcolor("text_muted"))
        p.drawText(QRectF(right + 14, top - 32, 120, 20), Qt.AlignLeft | Qt.AlignVCenter, tr("sensor"))

        # base with the blower
        base = QRectF(cx - tube_w, bottom, tube_w * 2.0, 78)
        p.setPen(Qt.NoPen)
        p.setBrush(t.qcolor("base"))
        p.drawRoundedRect(base, 8, 8)
        hub = QPointF(cx, bottom + 40)
        radius = min(tube_w * 0.8, 30.0)
        p.setBrush(t.qcolor("surface"))
        p.drawEllipse(hub, radius, radius)
        p.save()
        p.translate(hub)
        p.rotate(self._angle)
        p.setBrush(t.qcolor("accent") if self.pwm else t.qcolor("rotor"))
        for _ in range(6):
            p.drawRoundedRect(QRectF(2, -3.5, radius - 5, 7), 3, 3)
            p.rotate(60)
        p.restore()
        p.setBrush(t.qcolor("base"))
        p.drawEllipse(hub, 5, 5)

        # reference
        if self.ref_mm is not None:
            y = bottom - self.ref_mm * scale - ball / 2
            p.setPen(QPen(t.qcolor("reference"), 2, Qt.DashLine))
            p.drawLine(QPointF(left - 6, y), QPointF(right + 60, y))

        # twin, then the real ball over it
        if self.twin_mm is not None:
            c = QPointF(cx, self.y_of(self.twin_mm))
            p.setPen(QPen(t.qcolor("twin"), 2.5, Qt.DashLine))
            p.setBrush(t.qcolor("twin", 60))
            p.drawEllipse(c, ball / 2, ball / 2)
            p.setPen(t.qcolor("twin"))
            p.drawText(QRectF(right + 14, c.y() + 2, 130, 20), Qt.AlignLeft | Qt.AlignVCenter, tr("leg_twin"))
        if self.h_mm is not None:
            c = QPointF(cx, self.y_of(min(max(self.h_mm, 0.0), H_TOP_MM - BALL_MM)))
            colour = t.qcolor("height") if self.valid else t.qcolor("invalid")
            p.setPen(QPen(colour.darker(130), 1.5))
            p.setBrush(colour)
            p.drawEllipse(c, ball / 2, ball / 2)
            p.setPen(Qt.NoPen)
            p.setBrush(QColor(255, 255, 255, 110))
            p.drawEllipse(QPointF(c.x() - ball * 0.16, c.y() - ball * 0.18), ball * 0.13, ball * 0.13)
        p.end()
