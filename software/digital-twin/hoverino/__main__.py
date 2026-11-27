"""Start: python -m hoverino"""
import sys


def main() -> None:
    try:
        from PySide6.QtWidgets import QApplication
        import pyqtgraph  # noqa: F401
        import serial  # noqa: F401
    except ImportError as err:
        print(f"Missing dependency ({err}). Run:")
        print(f"    {sys.executable} -m pip install -r requirements.txt")
        sys.exit(1)
    from hoverino.gui.main_window import MainWindow

    app = QApplication(sys.argv)
    app.setApplicationName("Hoverino")
    window = MainWindow()
    window.show()
    sys.exit(app.exec())


if __name__ == "__main__":
    main()
