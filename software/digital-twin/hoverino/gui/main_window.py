"""The window of the console: tube on the left, plots and commands on the right."""
from __future__ import annotations

from pathlib import Path

from PySide6.QtCore import QSettings, Qt, QTimer
from PySide6.QtGui import QAction, QActionGroup
from PySide6.QtWidgets import (QApplication, QButtonGroup, QCheckBox, QComboBox, QDoubleSpinBox, QGridLayout,
                               QGroupBox, QHBoxLayout, QLabel, QMainWindow, QPushButton, QRadioButton, QSlider,
                               QSpinBox, QSplitter, QStyle, QVBoxLayout, QWidget)

from .. import protocol as P
from ..console import Console
from ..links import SerialLink, SimLink, list_ports
from .plots_view import PlotsView
from .strings import LANGUAGES, Words
from .theme import THEMES
from .tube_view import TubeView

TICK_MS = 20
PRESETS = (("P low", (0.35, 0.0, 0.0)), ("P high", (0.7, 0.0, 0.0)), ("PI", (0.5, 0.2, 0.0)), ("PID", (0.5, 0.2, 0.2)))
RECORD_FOLDER = Path(__file__).resolve().parents[2] / "recordings"     # beside the hoverino package
SIMULATED = "@simulated"


class MainWindow(QMainWindow):
    def __init__(self, console: Console | None = None, settings: QSettings | None = None):
        super().__init__()
        self.console = console or Console()
        self.settings = settings if settings is not None else QSettings("Hoverino", "console")
        self.words = Words(str(self.settings.value("language", "it")))
        self.theme = THEMES.get(str(self.settings.value("theme", "light")), THEMES["light"])
        self._syncing = False            # true while the widgets are being set from the board
        self._plot_due = 0
        self._last_info = None
        self.resize(1360, 820)
        self._build()
        self._retranslate()
        self._apply_theme()
        self._refresh_ports()
        self._show_state()
        self.timer = QTimer(self)
        self.timer.timeout.connect(self._tick)
        self.timer.start(TICK_MS)

    # --- construction --------------------------------------------------------------------------

    def _build(self) -> None:
        self.tube = TubeView()
        self.plots = PlotsView()

        # source
        self.box_source = QGroupBox()
        self.cmb_source = QComboBox()
        self.cmb_source.setMinimumContentsLength(16)
        self.cmb_source.setSizeAdjustPolicy(QComboBox.AdjustToMinimumContentsLengthWithIcon)
        self.btn_refresh = QPushButton()
        self.btn_refresh.setIcon(self.style().standardIcon(QStyle.SP_BrowserReload))
        self.btn_refresh.setFixedWidth(44)
        self.btn_connect = QPushButton()
        self.btn_connect.setCheckable(True)
        row = QHBoxLayout(self.box_source)
        row.addWidget(self.cmb_source, 1)
        row.addWidget(self.btn_refresh)
        row.addWidget(self.btn_connect)

        # run
        self.box_run = QGroupBox()
        self.btn_start = QPushButton()
        self.btn_start.setProperty("role", "start")
        self.btn_stop = QPushButton()
        self.btn_stop.setProperty("role", "stop")
        self.lbl_mode = QLabel()
        self.rad_pid = QRadioButton()
        self.rad_pc = QRadioButton()
        self.grp_mode = QButtonGroup(self)
        self.grp_mode.addButton(self.rad_pid)
        self.grp_mode.addButton(self.rad_pc)
        self.lbl_alarm = QLabel()
        self.lbl_alarm.setObjectName("alarm")
        self.lbl_alarm.hide()
        g = QGridLayout(self.box_run)
        g.addWidget(self.btn_start, 0, 0)
        g.addWidget(self.btn_stop, 0, 1)
        g.addWidget(self.lbl_mode, 1, 0, 1, 2)
        g.addWidget(self.rad_pid, 2, 0)
        g.addWidget(self.rad_pc, 2, 1)
        g.addWidget(self.lbl_alarm, 3, 0, 1, 2)

        # scenario
        self.box_scn = QGroupBox()
        self.cmb_scn = QComboBox()
        self.btn_scn_next = QPushButton()
        self.lbl_scn = QLabel()
        row = QHBoxLayout(self.box_scn)
        row.addWidget(self.cmb_scn, 1)
        row.addWidget(self.btn_scn_next)
        row.addWidget(self.lbl_scn)

        # reference
        self.box_ref = QGroupBox()
        self.sld_ref = QSlider(Qt.Horizontal)
        self.sld_ref.setRange(0, 45)                 # tens of millimetres
        self.spn_ref = QSpinBox()
        self.spn_ref.setRange(0, 450)
        self.spn_ref.setSingleStep(10)
        self.spn_ref.setSuffix(" mm")
        self.spn_ref.setKeyboardTracking(False)
        row = QHBoxLayout(self.box_ref)
        row.addWidget(self.sld_ref, 1)
        row.addWidget(self.spn_ref)

        # controller
        self.box_ctrl = QGroupBox()
        self.lbl_preset = QLabel()
        self.cmb_preset = QComboBox()
        self.spn_gain = {}
        g = QGridLayout(self.box_ctrl)
        g.addWidget(self.lbl_preset, 0, 0)
        g.addWidget(self.cmb_preset, 0, 1, 1, 5)
        for col, (key, step) in enumerate((("kp", 0.05), ("ki", 0.01), ("kd", 0.05))):
            spin = QDoubleSpinBox()
            spin.setRange(0.0, 10.0)
            spin.setDecimals(2)
            spin.setSingleStep(step)
            spin.setKeyboardTracking(False)
            self.spn_gain[key] = spin
            g.addWidget(QLabel(key.capitalize()), 1, 2 * col)
            g.addWidget(spin, 1, 2 * col + 1)
        self.chk_aw = QCheckBox()
        g.addWidget(self.chk_aw, 2, 0, 1, 6)

        # manual PWM
        self.box_pwm = QGroupBox()
        self.sld_pwm = QSlider(Qt.Horizontal)
        self.sld_pwm.setRange(0, 255)
        self.lbl_pwm = QLabel("0")
        self.lbl_pwm.setMinimumWidth(40)
        row = QHBoxLayout(self.box_pwm)
        row.addWidget(self.sld_pwm, 1)
        row.addWidget(self.lbl_pwm)

        # fault
        self.box_fault = QGroupBox()
        self.cmb_fault = QComboBox()
        QHBoxLayout(self.box_fault).addWidget(self.cmb_fault)

        # twin and recording
        self.box_extra = QGroupBox()
        self.chk_twin = QCheckBox()
        self.chk_twin.setChecked(True)
        self.btn_record = QPushButton()
        self.btn_record.setCheckable(True)
        self.lbl_record = QLabel()
        self.lbl_record.setWordWrap(True)
        col = QVBoxLayout(self.box_extra)
        col.addWidget(self.chk_twin)
        col.addWidget(self.btn_record)
        col.addWidget(self.lbl_record)

        controls = QWidget()
        g = QGridLayout(controls)
        g.setContentsMargins(6, 0, 6, 6)
        g.addWidget(self.box_source, 0, 0)
        g.addWidget(self.box_run, 1, 0)
        g.addWidget(self.box_scn, 2, 0)
        g.addWidget(self.box_ref, 0, 1)
        g.addWidget(self.box_ctrl, 1, 1, 2, 1)
        g.addWidget(self.box_pwm, 0, 2)
        g.addWidget(self.box_fault, 1, 2)
        g.addWidget(self.box_extra, 2, 2)
        for c, stretch in enumerate((5, 5, 4)):
            g.setColumnStretch(c, stretch)

        right = QSplitter(Qt.Vertical)
        right.addWidget(self.plots)
        right.addWidget(controls)
        right.setStretchFactor(0, 1)
        right.setStretchFactor(1, 0)
        split = QSplitter(Qt.Horizontal)
        split.addWidget(self.tube)
        split.addWidget(right)
        split.setStretchFactor(0, 0)
        split.setStretchFactor(1, 1)
        split.setSizes([360, 1000])
        self.setCentralWidget(split)

        # menu
        self.menu_view = self.menuBar().addMenu("")
        self.act_theme = {}
        group = QActionGroup(self)
        for key in THEMES:
            act = QAction(self, checkable=True)
            act.setChecked(key == self.theme.key)
            act.triggered.connect(lambda _=False, k=key: self._set_theme(k))
            group.addAction(act)
            self.menu_view.addAction(act)
            self.act_theme[key] = act
        self.menu_lang = self.menuBar().addMenu("")
        group = QActionGroup(self)
        for lang, name in zip(LANGUAGES, ("Italiano", "English")):
            act = QAction(name, self, checkable=True)
            act.setChecked(lang == self.words.language)
            act.triggered.connect(lambda _=False, l=lang: self._set_language(l))
            group.addAction(act)
            self.menu_lang.addAction(act)

        # signals
        self.btn_refresh.clicked.connect(self._refresh_ports)
        self.btn_connect.clicked.connect(self._toggle_connection)
        self.btn_start.clicked.connect(self.console.start)
        self.btn_stop.clicked.connect(self._stop)
        self.rad_pid.clicked.connect(lambda: self.console.set_mode("I"))
        self.rad_pc.clicked.connect(lambda: self.console.set_mode("C"))
        self.sld_ref.valueChanged.connect(lambda v: self._reference_edited(v * 10))
        self.spn_ref.valueChanged.connect(self._reference_edited)
        self.cmb_preset.activated.connect(self._preset_chosen)
        for spin in self.spn_gain.values():
            spin.valueChanged.connect(self._gains_edited)
        self.chk_aw.clicked.connect(lambda on: self.console.set_antiwindup(bool(on)))
        self.sld_pwm.valueChanged.connect(self._pwm_edited)
        self.cmb_fault.activated.connect(lambda i: self.console.set_fault(i))
        self.chk_twin.toggled.connect(self._twin_toggled)
        self.btn_record.clicked.connect(self._toggle_recording)
        self.cmb_scn.activated.connect(lambda i: self.console.start_scenario(i))
        self.btn_scn_next.clicked.connect(self.console.next_scenario_step)

    def _retranslate(self) -> None:
        tr = self.words
        self.setWindowTitle(tr("title"))
        self.box_source.setTitle(tr("source"))
        self.btn_refresh.setToolTip(tr("refresh"))
        self.btn_connect.setText(tr("disconnect") if self.console.connected else tr("connect"))
        self.box_run.setTitle(tr("run"))
        self.btn_start.setText(tr("start"))
        self.btn_stop.setText(tr("stop"))
        self.lbl_mode.setText(tr("mode"))
        self.rad_pid.setText(tr("mode_pid"))
        self.rad_pc.setText(tr("mode_pc"))
        self.box_ref.setTitle(tr("reference"))
        self.box_ctrl.setTitle(tr("controller"))
        self.lbl_preset.setText(tr("preset"))
        current = self.cmb_preset.currentIndex()
        self.cmb_preset.clear()
        self.cmb_preset.addItems([name for name, _ in PRESETS] + [tr("custom")])
        self.cmb_preset.setCurrentIndex(max(current, 0))
        self.chk_aw.setText(tr("antiwindup"))
        self.box_pwm.setTitle(tr("manual_pwm"))
        self.box_fault.setTitle(tr("fault"))
        current = self.cmb_fault.currentIndex()
        self.cmb_fault.clear()
        self.cmb_fault.addItems(list(tr("fault_names")))
        self.cmb_fault.setCurrentIndex(max(current, 0))
        self.box_extra.setTitle(tr("extras"))
        self.box_scn.setTitle(tr("scenario"))
        current = self.cmb_scn.currentIndex()
        self.cmb_scn.clear()
        self.cmb_scn.addItems(list(tr("scenario_names")))
        self.cmb_scn.setCurrentIndex(max(current, 0))
        self.btn_scn_next.setText(tr("next_step"))
        self.chk_twin.setText(tr("twin"))
        self.btn_record.setText(tr("recording") if self.console.recorder.active else tr("record"))
        self.menu_view.setTitle(tr("view"))
        self.act_theme["light"].setText(tr("theme_light"))
        self.act_theme["dark"].setText(tr("theme_dark"))
        self.menu_lang.setTitle(tr("language"))
        if self.cmb_source.count():
            self.cmb_source.setItemText(0, tr("simulated"))
        self.tube.words = self.plots.words = tr
        self.plots.apply_style()
        self.tube.update()

    def _apply_theme(self) -> None:
        app = QApplication.instance()
        app.setPalette(self.theme.palette())
        app.setStyleSheet(self.theme.stylesheet())
        self.tube.theme = self.plots.theme = self.theme
        self.plots.apply_style()
        self.tube.update()

    def _set_theme(self, key: str) -> None:
        self.theme = THEMES[key]
        self.settings.setValue("theme", key)
        self._apply_theme()

    def _set_language(self, language: str) -> None:
        self.words = Words(language)
        self.settings.setValue("language", language)
        self._retranslate()
        self._show_state()

    # --- connection ----------------------------------------------------------------------------

    def _refresh_ports(self) -> None:
        wanted = self.cmb_source.currentData() or self.settings.value("source", SIMULATED)
        self.cmb_source.clear()
        self.cmb_source.addItem(self.words("simulated"), SIMULATED)
        for device, description in list_ports():
            self.cmb_source.addItem(f"{device}  ({description})", device)
        index = self.cmb_source.findData(wanted)
        self.cmb_source.setCurrentIndex(index if index >= 0 else 0)

    def _toggle_connection(self) -> None:
        if self.console.connected:
            self.disconnect_link()
        else:
            source = self.cmb_source.currentData()
            self.connect_link(SimLink() if source == SIMULATED else SerialLink(source))
            self.settings.setValue("source", source)

    def connect_link(self, link) -> None:
        try:
            self.console.connect(link)
        except Exception as err:                         # a busy or missing port
            self.console.link = None
            self.statusBar().showMessage(f"{self.words('connect_failed')}: {err}", 8000)
        self.console.twin_enabled = self.chk_twin.isChecked()
        self._show_twin_in_plots()
        self._last_info = None
        self._show_state()

    def disconnect_link(self) -> None:
        self.console.disconnect()
        self.btn_record.setChecked(False)
        self.tube.clear()
        self.plots.show_rows([])
        self._show_state()

    # --- commands from the widgets -------------------------------------------------------------

    def _stop(self) -> None:
        self.console.stop()
        self._set_quietly(self.sld_pwm, 0)
        self.lbl_pwm.setText("0")

    def _reference_edited(self, value: int) -> None:
        if self._syncing:
            return
        self._set_quietly(self.sld_ref, value // 10)
        self._set_quietly(self.spn_ref, value)
        self.console.set_reference(value)

    def _preset_chosen(self, index: int) -> None:
        if index < len(PRESETS):
            for spin, value in zip(self.spn_gain.values(), PRESETS[index][1]):
                self._set_quietly(spin, value)
            self.console.set_gains(*PRESETS[index][1])

    def _gains_edited(self) -> None:
        if self._syncing:
            return
        gains = tuple(round(self.spn_gain[k].value(), 2) for k in ("kp", "ki", "kd"))
        self._show_preset(gains)
        self.console.set_gains(*gains)

    def _pwm_edited(self, value: int) -> None:
        self.lbl_pwm.setText(str(value))
        self.console.set_manual_pwm(value)

    def _twin_toggled(self, on: bool) -> None:
        self.console.twin_enabled = on
        self._show_twin_in_plots()

    def _show_twin_in_plots(self) -> None:
        """The twin is in the legends only when there is one to show (not beside the simulated board)."""
        show = self.chk_twin.isChecked() and (not self.console.connected or self.console.twin is not None)
        if show != self.plots.show_twin:
            self.plots.show_twin = show
            self.plots.apply_style()

    def _toggle_recording(self) -> None:
        if self.console.recorder.active:
            self.console.stop_recording()
            self.lbl_record.setText(f"{self.words('saved')} {self.console.recorder.path}")
        elif self.console.connected:
            path = self.console.start_recording(RECORD_FOLDER)
            self.lbl_record.setText(str(path.name))
        self.btn_record.setChecked(self.console.recorder.active)
        self.btn_record.setText(self.words("recording") if self.console.recorder.active else self.words("record"))

    # --- from the board to the widgets ---------------------------------------------------------

    @staticmethod
    def _set_quietly(widget, value) -> None:
        widget.blockSignals(True)
        widget.setValue(value)
        widget.blockSignals(False)

    def _show_preset(self, gains) -> None:
        for index, (_, values) in enumerate(PRESETS):
            if all(abs(a - b) < 0.005 for a, b in zip(gains, values)):
                self.cmb_preset.setCurrentIndex(index)
                return
        self.cmb_preset.setCurrentIndex(len(PRESETS))

    def _tick(self) -> None:
        try:
            self.console.poll()
        except Exception as err:                         # the cable was pulled
            self.statusBar().showMessage(str(err), 8000)
            self.disconnect_link()
            return
        self.tube.advance(TICK_MS / 1000.0)
        self._plot_due += 1
        if self._plot_due >= 3:                          # plots at about 16 Hz
            self._plot_due = 0
            self._show_state()

    def _show_state(self) -> None:
        tr, c = self.words, self.console
        connected = c.connected
        last = c.last
        s = last.sample if last else None
        running = bool(s and s.running)
        self.btn_connect.setChecked(connected)
        self.btn_connect.setText(tr("disconnect") if connected else tr("connect"))
        self.cmb_source.setEnabled(not connected)
        self.btn_refresh.setEnabled(not connected)
        for w in (self.box_run, self.box_ref, self.box_ctrl, self.box_fault, self.btn_record, self.box_scn):
            w.setEnabled(connected)
        self.btn_scn_next.setEnabled(connected and c.scenario != 0)
        if not self.cmb_scn.view().isVisible():
            self.cmb_scn.setCurrentIndex(c.scenario if connected else 0)
        self.lbl_scn.setText(f"{tr('step')} {c.scenario_step}" if (connected and c.scenario) else "")
        self.btn_start.setEnabled(connected and not running)
        self.box_pwm.setEnabled(bool(connected and running and s.mode == "C"))
        self.chk_twin.setEnabled(not connected or c.twin is not None)

        if s is not None:
            self._syncing = True
            (self.rad_pc if s.mode == "C" else self.rad_pid).setChecked(True)
            if not (self.sld_ref.isSliderDown() or self.spn_ref.hasFocus()):
                self._set_quietly(self.sld_ref, s.ref_mm // 10)
                self._set_quietly(self.spn_ref, s.ref_mm)
            if not self.cmb_fault.view().isVisible():
                self.cmb_fault.setCurrentIndex(s.fault)
            if not running:
                self._set_quietly(self.sld_pwm, 0)
                self.lbl_pwm.setText("0")
            self._syncing = False
            self.tube.set_state(s.h_mm, s.ref_mm if s.mode != "C" else None, s.pwm, running, s.status != 2, s.mode,
                                last.twin_h_mm if self.chk_twin.isChecked() else None)
            self.plots.show_rows(c.history)

        info = c.info
        if info != self._last_info:
            self._last_info = info
            self._syncing = True
            gains = (info.kp, info.ki, info.kd)
            if None not in gains and not any(sp.hasFocus() for sp in self.spn_gain.values()):
                for spin, value in zip(self.spn_gain.values(), gains):
                    self._set_quietly(spin, value)
                self._show_preset(gains)
            if info.antiwindup is not None:
                self.chk_aw.setChecked(info.antiwindup)
            self._syncing = False

        alarm = {1: tr("alarm_sensor"), 2: tr("alarm_pc")}.get(info.alarm or 0) if connected else None
        self.lbl_alarm.setVisible(bool(alarm) and not running)
        self.lbl_alarm.setText(alarm or "")

        if not connected:
            self.statusBar().showMessage(tr("not_connected"))
            return
        parts = [f"{tr('connected_to')} {tr('simulated') if getattr(c.link, 'is_simulated', False) else c.link.name}"]
        if c.seconds_without_data() > 1.5:
            parts.append(tr("no_data").upper())
        if info.version:
            parts.append(f"{tr('firmware')} {info.version}")
        if info.sensor_present is not None:
            parts.append(tr("sensor_ok") if info.sensor_present else tr("sensor_missing"))
        if info.max_period_ms is not None:
            parts.append(f"{tr('longest')} {info.max_period_ms} ms")
        if info.overruns is not None:
            parts.append(f"{tr('overruns')} {info.overruns}")
        if c.messages:
            parts.append(c.messages[-1])
        self.statusBar().showMessage("   ·   ".join(parts))

    def closeEvent(self, event) -> None:
        self.timer.stop()
        self.console.disconnect()                        # stops the blower first
        super().closeEvent(event)
