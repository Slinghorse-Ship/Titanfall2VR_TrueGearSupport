@echo off
setlocal
if not "%~1"=="" exit /b 2
for %%P in (pwsh.exe) do set "PS=%%~$PATH:P"
if not defined PS set "PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
"%PS%" -NoProfile -File "%~dp0TrueGear\Start-TrueGear.ps1"
if errorlevel 1 (
  pause
  exit /b 1
)
exit /b 0
