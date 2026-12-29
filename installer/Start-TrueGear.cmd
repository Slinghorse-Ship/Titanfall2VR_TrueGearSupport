@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "kit=%~dp0TrueGear"
set "program=%LOCALAPPDATA%\Programs\CircuitLordVRModInstaller"
set "sys=%SystemRoot%\System32"
set "CIRCUITLORD_LOCAL_MANIFEST=%kit%\truegear-manifest-v4.json"
set "TRUEGEAR_NO_CONTROLLER_HAPTICS=1"
set "check="
set "oldcp="
if /i "%~1"=="-Check" set "check=1"
if not "%~1"=="" if not defined check if /i not "%~1"=="-NoControllerHaptics" exit /b 2
if not "%~2"=="" if not defined check exit /b 2
if not "%~2"=="" if /i not "%~2"=="-NoControllerHaptics" exit /b 2
if not "%~3"=="" exit /b 2
if not exist "%program%\CircuitLordVRModInstaller.exe" goto missing
if not exist "%kit%\catalog.in" goto damaged
if not "%kit:~1,1%"==":" goto writeerror
pushd "%kit%" || goto damaged
call :verify "Titanfall2VR_truegear.zip" @ARCHIVE@
if errorlevel 1 goto corrupt
call :verify "catalog.in" @CATALOG@
if errorlevel 1 goto corrupt
if /i "%~1"=="-NoControllerHaptics" goto catalog
if /i "%~2"=="-NoControllerHaptics" goto catalog
if defined XR_API_LAYER_PATH goto conflict
if defined XR_ENABLE_API_LAYERS goto conflict
if not "%kit:;=%"=="%kit%" goto conflict
for /f "delims=" %%F in ('dir /a:-d /b "openxr\*.json"') do if /i not "%%F"=="truegear-openxr.json" goto conflict
call :verify "openxr\TF2VR_OpenXRVibrations.dll" @BRIDGE@
if errorlevel 1 goto corrupt
call :verify "openxr\truegear-openxr.json" @LAYER@
if errorlevel 1 goto corrupt
rem Resolve the verified OpenXR layer before the first install or an update.
rem Only CircuitLord and its child processes inherit these settings.
set "TRUEGEAR_NO_CONTROLLER_HAPTICS="
set "XR_API_LAYER_PATH=%kit%\openxr"
set "XR_ENABLE_API_LAYERS=XR_APILAYER_TF2VR_truegear"

:catalog
popd

rem Preserve Unicode paths and treat catalog lines as data, never as commands.
for /f "tokens=2 delims=:." %%C in ('chcp') do set "oldcp=%%C"
if not defined oldcp goto writeerror
chcp 65001 >nul || goto writeerror
setlocal EnableDelayedExpansion
set "uri=!kit:\=/!/Titanfall2VR_truegear.zip"
set "uri=!uri:%%=%%25!"
set "uri=!uri: =%%20!"
set "uri=!uri:#=%%23!"
> "!CIRCUITLORD_LOCAL_MANIFEST!" (
    for /f "usebackq delims=" %%L in ("!kit!\catalog.in") do (
        setlocal DisableDelayedExpansion
        set "line=%%L"
        setlocal EnableDelayedExpansion
        if "!line:~0,1!"=="@" (echo("file:///!uri!") else echo(!line!
        endlocal
        endlocal
    )
)
if errorlevel 1 goto writeerror
if not exist "!CIRCUITLORD_LOCAL_MANIFEST!" goto writeerror
endlocal
if defined check (
    set CIRCUITLORD_LOCAL_MANIFEST
    if defined XR_API_LAYER_PATH set XR_API_LAYER_PATH
    if defined XR_ENABLE_API_LAYERS set XR_ENABLE_API_LAYERS
    if defined TRUEGEAR_NO_CONTROLLER_HAPTICS set TRUEGEAR_NO_CONTROLLER_HAPTICS
    chcp %oldcp: =% >nul
    exit /b 0
)
chcp %oldcp: =% >nul
start "" /D "%program%" "%program%\CircuitLordVRModInstaller.exe"
exit /b %errorlevel%

:verify
"%sys%\certutil.exe" -hashfile "%~1" SHA256 2>nul | "%sys%\findstr.exe" /i /x /l /c:"%~2" >nul
exit /b %errorlevel%

:conflict
popd
echo An unexpected OpenXR layer or path is present. Your settings were left unchanged.
goto fail
:missing
echo Install CircuitLord's VR Mod Installer first.
goto fail
:writeerror
echo Extract the complete ZIP to a writable folder on a local drive.
goto fail
:corrupt
popd
:damaged
echo The launcher kit is incomplete or damaged. Extract the complete ZIP again.
:fail
if defined oldcp chcp %oldcp: =% >nul
if not defined check pause
exit /b 1
