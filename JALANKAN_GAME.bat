@echo off
cd /d "%~dp0"
if not exist "build-mingw\BilliardGame.exe" (
  echo BilliardGame.exe belum ada. Jalankan BUILD_MINGW.bat dulu.
  pause
  exit /b 1
)
start "" "build-mingw\BilliardGame.exe"
