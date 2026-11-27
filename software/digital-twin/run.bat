@echo off
setlocal
cd /d "%~dp0"

rem Interpreter: the launcher "py -3" if there is one, otherwise "python" from the PATH.
set "PY=py -3"
py -3 -c "import sys" >nul 2>&1 || set "PY=python"
%PY% -c "import sys" >nul 2>&1 || goto :nopython

rem Packages: installed only if they are missing.
%PY% -c "import PySide6, pyqtgraph, numpy, serial" >nul 2>&1
if errorlevel 1 (
    echo First run: installing the packages ^(PySide6, pyqtgraph, numpy, pyserial^)...
    %PY% -m pip install -r requirements.txt
    if errorlevel 1 goto :errore
)

%PY% -m hoverino
if errorlevel 1 goto :errore
exit /b 0

:nopython
echo.
echo Python not found. Install it from python.org and tick "Add python.exe to PATH".
pause
exit /b 1

:errore
echo.
echo It did not start: read the error message above.
pause
exit /b 1
