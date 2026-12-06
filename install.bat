@echo off
setlocal
set "SRC=%~dp0build-release\VoiceRack_artefacts\Release\VST3\Voice Rack.vst3"
set "DST=C:\Program Files\Common Files\VST3\Voice Rack.vst3"

if not exist "%SRC%\Contents\x86_64-win\Voice Rack.vst3" (
  echo [ERROR] Build artifact not found:
  echo   %SRC%
  echo Run this first:  bash build.sh Release --bump
  exit /b 1
)

net session >nul 2>&1
if errorlevel 1 (
  echo [ERROR] Right-click this file and choose "Run as administrator".
  exit /b 1
)

echo Installing Voice Rack from local build...
robocopy "%SRC%" "%DST%" /E /NFL /NDL /NJH /NJS /NP
if errorlevel 8 (
  echo [ERROR] Copy failed.
  exit /b 1
)

echo Done. Restart your DAW so it rescans VST3 plugins.
endlocal
