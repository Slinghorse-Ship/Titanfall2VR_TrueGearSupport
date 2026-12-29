@echo off
setlocal
set "TGROOT=%LOCALAPPDATA%\TF2VR-TrueGear"
set "TGPY=%TGROOT%\build-tools\py\python.exe"
set "MODE="
if /i "%~1"=="-Report" goto :report
if /i "%~1"=="-NoControllerHaptics" set "MODE=-NoControllerHaptics"
if not "%~1"=="" if not defined MODE if /i not "%~1"=="-ControllerHaptics" exit /b 2
if not "%~2"=="" exit /b 2
if exist "%TGPY%" if exist "%TGROOT%\truegear-manifest-v4.json" goto :rog
powershell.exe -NoProfile -File "%~dp0Start-TrueGear.ps1" %MODE%
goto :done
:rog
"%TGPY%" -I -B "%~dp0Start-TrueGear-ROG.py" %MODE%
goto :done
:report
if exist "%TGPY%" (
  "%TGPY%" -I -B "%~dp0report.py"
) else (
  py -3 -I -B "%~dp0report.py"
)
pause
exit /b
:done
if errorlevel 1 (
  pause
  exit /b 1
)
exit /b 0
