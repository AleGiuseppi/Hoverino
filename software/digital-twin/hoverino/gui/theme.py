"""Light and dark themes for the projector: colour tokens, Qt palette and stylesheet.

Same palette as PIDgeon, so that the two programs look alike in class. Every colour of the window,
of the plots and of the tube view comes from here.
"""
from __future__ import annotations

from dataclasses import dataclass

from PySide6.QtGui import QColor, QPalette


@dataclass(frozen=True)
class Theme:
    key: str
    window: str
    surface: str
    surface_alt: str
    border: str
    text: str
    text_muted: str
    accent: str
    accent_text: str
    grid: str
    # series
    height: str          # the real ball: curve and ball
    reference: str
    twin: str            # the twin: dashed curves and translucent ball
    command: str         # PWM
    terms: tuple         # P, I, D
    # tube view
    glass: str
    air: str
    base: str
    rotor: str
    invalid: str
    # buttons
    btn_start: str
    btn_stop: str

    def qcolor(self, key: str, alpha: int | None = None) -> QColor:
        c = QColor(getattr(self, key))
        if alpha is not None:
            c.setAlpha(alpha)
        return c

    def palette(self) -> QPalette:
        p = QPalette()
        window, surface, text = QColor(self.window), QColor(self.surface), QColor(self.text)
        for group in (QPalette.Active, QPalette.Inactive, QPalette.Disabled):
            p.setColor(group, QPalette.Window, window)
            p.setColor(group, QPalette.Base, surface)
            p.setColor(group, QPalette.AlternateBase, QColor(self.surface_alt))
            p.setColor(group, QPalette.Button, QColor(self.surface_alt))
            p.setColor(group, QPalette.ToolTipBase, surface)
            p.setColor(group, QPalette.ToolTipText, text)
            p.setColor(group, QPalette.Highlight, QColor(self.accent))
            p.setColor(group, QPalette.HighlightedText, QColor(self.accent_text))
            ink = text if group != QPalette.Disabled else QColor(self.text_muted)
            for role in (QPalette.WindowText, QPalette.Text, QPalette.ButtonText):
                p.setColor(group, role, ink)
        return p

    def stylesheet(self) -> str:
        t = self
        return f"""
        QWidget {{ font-size: 11pt; }}
        QSlider::groove:horizontal {{ height: 8px; background: {t.border}; border-radius: 4px; }}
        QSlider::sub-page:horizontal {{ background: {t.accent}; border-radius: 4px; }}
        QSlider::handle:horizontal {{
            width: 22px; height: 22px; margin: -8px 0; border-radius: 11px;
            background: {t.accent}; border: 2px solid {t.surface};
        }}
        QSlider::sub-page:horizontal:disabled, QSlider::handle:horizontal:disabled {{ background: {t.border}; }}
        QDoubleSpinBox, QSpinBox, QComboBox {{
            background: {t.surface}; color: {t.text}; border: 1px solid {t.border};
            border-radius: 4px; padding: 3px 6px; min-height: 26px;
        }}
        QComboBox QAbstractItemView {{
            background: {t.surface}; color: {t.text};
            selection-background-color: {t.accent}; selection-color: {t.accent_text};
        }}
        QPushButton {{
            background: {t.surface_alt}; color: {t.text}; border: 1px solid {t.border};
            border-radius: 6px; padding: 8px 12px; font-weight: bold; min-height: 30px;
        }}
        QPushButton:checked {{ background: {t.accent}; color: {t.accent_text}; border: none; }}
        QPushButton[role="start"] {{ background: {t.btn_start}; color: #ffffff; border: none; font-size: 14pt; }}
        QPushButton[role="stop"] {{ background: {t.btn_stop}; color: #ffffff; border: none; font-size: 14pt; }}
        QPushButton:disabled {{ background: {t.window}; color: {t.text_muted}; border: 1px dashed {t.border}; }}
        QGroupBox {{ border: 1px solid {t.border}; border-radius: 6px; margin-top: 12px; padding: 6px; }}
        QGroupBox::title {{ subcontrol-origin: margin; left: 8px; padding: 0 4px; color: {t.text_muted}; }}
        QCheckBox::indicator, QRadioButton::indicator {{ width: 18px; height: 18px; }}
        QMenuBar {{ background: {t.window}; color: {t.text}; }}
        QMenuBar::item:selected {{ background: {t.surface_alt}; }}
        QMenu {{ background: {t.surface}; color: {t.text}; border: 1px solid {t.border}; }}
        QMenu::item:selected {{ background: {t.accent}; color: {t.accent_text}; }}
        QStatusBar {{ background: {t.window}; color: {t.text_muted}; }}
        QSplitter::handle {{ background: {t.border}; }}
        QLabel#alarm {{ background: {t.btn_stop}; color: #ffffff; border-radius: 6px; padding: 6px 10px; font-weight: bold; }}
        """


LIGHT = Theme(
    key="light",
    window="#f4f4f2", surface="#fcfcfb", surface_alt="#e6e6e2", border="#c9c9c3",
    text="#0b0b0b", text_muted="#52514e", accent="#1f5fb0", accent_text="#ffffff", grid="#d9d9d4",
    height="#2a78d6", reference="#e34948", twin="#8f3d81", command="#1a1a19",
    terms=("#2a78d6", "#eb6834", "#1baf7a"),
    glass="#9fb8cf", air="#eaf3fb", base="#3c4650", rotor="#8a96a3", invalid="#9a9a94",
    btn_start="#008300", btn_stop="#c93a3a",
)

DARK = Theme(
    key="dark",
    window="#121212", surface="#1a1a19", surface_alt="#2a2a28", border="#3d3d3a",
    text="#f2f2ef", text_muted="#b5b5ad", accent="#3987e5", accent_text="#0b0b0b", grid="#33333a",
    height="#3987e5", reference="#e66767", twin="#d24bbc", command="#f2f2ef",
    terms=("#3987e5", "#d95926", "#199e70"),
    glass="#55708a", air="#16212d", base="#aab4be", rotor="#6f7b88", invalid="#7c7c76",
    btn_start="#1f8f1f", btn_stop="#c94a4a",
)

THEMES = {LIGHT.key: LIGHT, DARK.key: DARK}
