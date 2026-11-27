"""The words of the window, in Italian and in English."""
from __future__ import annotations

STRINGS = {
    "title": ("Hoverino", "Hoverino"),
    "source": ("Sorgente", "Source"),
    "simulated": ("Hoverino simulato", "Simulated Hoverino"),
    "refresh": ("Aggiorna", "Refresh"),
    "connect": ("Collega", "Connect"),
    "disconnect": ("Scollega", "Disconnect"),
    "run": ("Marcia", "Run"),
    "start": ("AVVIA", "START"),
    "stop": ("FERMA", "STOP"),
    "mode": ("Modalità", "Mode"),
    "mode_pid": ("PID a bordo", "On-board PID"),
    "mode_pc": ("PWM dal PC", "PWM from the PC"),
    "reference": ("Riferimento", "Reference"),
    "controller": ("Controllore", "Controller"),
    "preset": ("Preset", "Preset"),
    "custom": ("personalizzato", "custom"),
    "antiwindup": ("Anti-windup", "Anti-windup"),
    "manual_pwm": ("PWM a mano", "Manual PWM"),
    "fault": ("Guasto software", "Software fault"),
    "fault_names": (("nessuno", "blocco", "scostamento +50 mm", "picchi ±150 mm", "lettura mancante"),
                    ("none", "freeze", "offset +50 mm", "spikes ±150 mm", "dropout")),
    "extras": ("Gemello e registrazione", "Twin and recording"),
    "scenario": ("Scenario", "Scenario"),
    "scenario_names": (("nessuno", "1  solo P: Kp", "2  PI: Ki", "3  PID: Kd"),
                       ("none", "1  P only: Kp", "2  PI: Ki", "3  PID: Kd")),
    "next_step": ("Passo successivo", "Next step"),
    "step": ("passo", "step"),
    "twin": ("Gemello digitale in parallelo", "Digital twin running beside it"),
    "record": ("Registra", "Record"),
    "recording": ("Registrazione in corso", "Recording"),
    "saved": ("Salvato in", "Saved to"),
    "view": ("Vista", "View"),
    "theme_light": ("Tema chiaro", "Light theme"),
    "theme_dark": ("Tema scuro", "Dark theme"),
    "language": ("Lingua", "Language"),
    "height": ("Altezza [mm]", "Height [mm]"),
    "pwm_axis": ("PWM", "PWM"),
    "terms_axis": ("Contributi", "Terms"),
    "time": ("Tempo [s]", "Time [s]"),
    "leg_height": ("altezza", "height"),
    "leg_reference": ("riferimento", "reference"),
    "leg_twin": ("gemello", "twin"),
    "leg_pwm": ("PWM", "PWM"),
    "not_connected": ("Non collegato", "Not connected"),
    "connected_to": ("Collegato a", "Connected to"),
    "no_data": ("nessun dato dalla scheda", "no data from the board"),
    "firmware": ("firmware", "firmware"),
    "sensor_ok": ("sensore presente", "sensor present"),
    "sensor_missing": ("SENSORE ASSENTE", "SENSOR MISSING"),
    "longest": ("periodo più lungo", "longest period"),
    "overruns": ("ritardi", "overruns"),
    "alarm_sensor": ("ALLARME: sensore perso", "ALARM: sensor lost"),
    "alarm_pc": ("ALLARME: PC perso", "ALARM: PC lost"),
    "running": ("IN MARCIA", "RUNNING"),
    "stopped": ("FERMO", "STOPPED"),
    "invalid": ("lettura non valida", "invalid reading"),
    "connect_failed": ("Collegamento non riuscito", "Could not connect"),
    "seat": ("fondo", "seat"),
    "sensor": ("sensore", "sensor"),
}

LANGUAGES = ("it", "en")


class Words:
    def __init__(self, language: str = "it"):
        self.language = language if language in LANGUAGES else "it"

    def __call__(self, key: str):
        return STRINGS[key][LANGUAGES.index(self.language)]
