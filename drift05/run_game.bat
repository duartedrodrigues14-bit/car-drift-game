@echo off
cd /d "%~dp0"
if exist "build\Release\DriftRealista.exe" (
  start "" "build\Release\DriftRealista.exe"
) else if exist "build\DriftRealista.exe" (
  start "" "build\DriftRealista.exe"
) else (
  echo O jogo ainda nao foi compilado.
  echo Executa build_windows.bat primeiro.
  pause
)
