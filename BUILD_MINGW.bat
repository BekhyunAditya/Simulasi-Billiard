@echo off
setlocal
cd /d "%~dp0"

REM Atur lokasi SFML jika berbeda, misalnya:
REM set "SFML_DIR=D:\Libraries\SFML-3.1.0\lib\cmake\SFML"
if not defined SFML_DIR set "SFML_DIR=C:\SFML-3.1.0\lib\cmake\SFML"

where cmake >nul 2>&1
if errorlevel 1 (
  echo ERROR: cmake belum tersedia di PATH.
  pause
  exit /b 1
)
where g++ >nul 2>&1
if errorlevel 1 (
  echo ERROR: g++ MinGW belum tersedia di PATH.
  pause
  exit /b 1
)
if not exist "%SFML_DIR%\SFMLConfig.cmake" (
  echo ERROR: SFMLConfig.cmake tidak ditemukan di:
  echo %SFML_DIR%
  echo Ubah variabel SFML_DIR pada file ini atau set lewat terminal.
  pause
  exit /b 1
)

cmake -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release "-DSFML_DIR=%SFML_DIR%"
if errorlevel 1 (
  echo ERROR: konfigurasi CMake gagal.
  pause
  exit /b 1
)
cmake --build build-mingw --parallel
if errorlevel 1 (
  echo ERROR: kompilasi gagal. Periksa kecocokan SFML dan compiler.
  pause
  exit /b 1
)
ctest --test-dir build-mingw --output-on-failure
if errorlevel 1 (
  echo PERINGATAN: ada tes yang gagal.
  pause
  exit /b 1
)
echo.
echo SELESAI. Jalankan: build-mingw\BilliardGame.exe
pause
