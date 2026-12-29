@echo off
setlocal
set "TGROOT=%LOCALAPPDATA%\TF2VR-TrueGear"
if exist "%TGROOT%\build-tools\py\python.exe" if exist "%TGROOT%\truegear-manifest-v4.json" goto :rog
powershell.exe -NoProfile -File "%~dp0Start-TrueGear.ps1" -NoControllerHaptics
goto :done
:rog
"%TGROOT%\build-tools\py\python.exe" -I -B "%~dp0Start-TrueGear-ROG.py" -NoControllerHaptics
:done
if errorlevel 1 pause
