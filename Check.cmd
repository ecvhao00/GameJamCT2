@echo off
setlocal
cd /d "%~dp0"
set "UE=%ProgramFiles%\Epic Games\UE_5.8"
if defined UE58_ROOT set "UE=%UE58_ROOT%"
set "EDITOR=%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
set "PROJECT=%CD%\SpringDrop.uproject"
if not exist "%EDITOR%" (
  echo Unreal Engine 5.8 not found. Set UE58_ROOT to its installation folder.
  exit /b 1
)
call "%UE%\Engine\Build\BatchFiles\Build.bat" SpringDropEditor Win64 Development "-Project=%PROJECT%" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=3
if errorlevel 1 exit /b 1
if not exist "Saved\Checks" mkdir "Saved\Checks"
for %%F in (30 60 120) do (
  call :Scenario %%F
  if errorlevel 1 exit /b 1
)
set "LOG=%CD%\Saved\Checks\Menu.log"
echo Checking title, stage selection, ratings and saved records...
"%EDITOR%" "%PROJECT%" -game -NoLiveCoding -unattended -nosplash -nop4 -nosound -nullrhi -benchmark -fps=60 -CoilMenuCheck "-abslog=%LOG%"
if errorlevel 1 exit /b 1
findstr /C:"MENU TEST" "%LOG%"
findstr /C:"MENU TEST FAIL" /C:"Ensure condition failed" /C:"Fatal error:" /C:": Error:" "%LOG%" >nul
if not errorlevel 1 exit /b 1
findstr /C:"MENU TEST END failures=0" "%LOG%" >nul
if errorlevel 1 exit /b 1
echo All three rates and menu checks passed.
exit /b 0

:Scenario
set "LOG=%CD%\Saved\Checks\Coil-%1.log"
echo Running at %1 Hz...
"%EDITOR%" "%PROJECT%" -game -NoLiveCoding -unattended -nosplash -nop4 -nosound -nullrhi -benchmark -fps=%1 -CoilCheck "-abslog=%LOG%"
if errorlevel 1 exit /b 1
findstr /C:"Display: COIL " "%LOG%" > "Saved\Checks\Summary-%1.txt"
findstr /C:"COIL END" /C:"COIL RANGE" /C:"COIL FAIL" "%LOG%"
findstr /C:"COIL FAIL" /C:"Ensure condition failed" /C:"Fatal error:" /C:": Error:" "%LOG%" >nul
if not errorlevel 1 exit /b 1
findstr /C:"COIL END hz=%1 failures=0" "%LOG%" >nul
if errorlevel 1 exit /b 1
exit /b 0
