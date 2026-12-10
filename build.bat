@echo off
setlocal
cd /d "%~dp0"

rem TinyCC lookup: either set TCC to a full path, or put tcc.exe on PATH.
if not defined TCC set "TCC=tcc.exe"
"%TCC%" -v >nul 2>nul
if errorlevel 1 (
  echo.
  echo TinyCC ^(tcc.exe^) was not found.
  echo Install it from https://bellard.org/tcc/
  echo Then either add its folder to PATH, or set the full path:
  echo   set TCC=C:\path\to\tcc.exe
  echo.
  exit /b 1
)

if not exist "%~dp0bin" mkdir "%~dp0bin"
"%TCC%" -Wall -O2 -o "%~dp0bin\v0idcursor.exe" src\main.c -luser32 -lgdi32 -lshell32 -lcomdlg32 -lole32 -ladvapi32 -lkernel32
if errorlevel 1 (
  echo Build failed.
  exit /b 1
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\embed-icon.ps1" -Exe "%~dp0bin\v0idcursor.exe" -Ico "%~dp0assets\icon.ico"
if errorlevel 1 (
  echo WARNING: could not embed the EXE icon ^(the build still works^).
)
echo Build OK: bin\v0idcursor.exe
