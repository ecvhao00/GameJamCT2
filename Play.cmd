@echo off
setlocal
cd /d "%~dp0"
set "UE=%ProgramFiles%\Epic Games\UE_5.8"
if defined UE58_ROOT set "UE=%UE58_ROOT%"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" (
  echo Unreal Engine 5.8 not found. Set UE58_ROOT to its installation folder.
  pause
  exit /b 1
)
call "%UE%\Engine\Build\BatchFiles\Build.bat" SpringDropEditor Win64 Development "-Project=%CD%\SpringDrop.uproject" -WaitMutex -NoHotReloadFromIDE
if errorlevel 1 (
  echo Build failed. Close the project editor if Live Coding is active.
  pause
  exit /b 1
)
"%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\SpringDrop.uproject" -game -windowed -ResX=1440 -ResY=810 -NoSplash
