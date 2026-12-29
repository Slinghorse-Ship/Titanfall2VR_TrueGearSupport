@echo off
setlocal
set "PY=%LOCALAPPDATA%\TF2VR-TrueGear\build-tools\py\python.exe"
if exist "%PY%" (
  "%PY%" -I -B "%~dp0report.py"
) else (
  py -3 -I -B "%~dp0report.py"
)
pause
