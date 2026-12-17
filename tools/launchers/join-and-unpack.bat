@echo off
rem Double-click: joins the downloaded parts, checks them and unpacks the game folder next to them (Windows 10 or newer).
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "first="
for %%f in (*.tar.gz.part00) do set "first=%%f"
if not defined first (echo No parts found next to this file. & pause & exit /b 1)
set "name=!first:.part00=!"
if not exist SHA256SUMS (echo SHA256SUMS is missing. Download it from the same release page into this folder, then run this again. & pause & exit /b 1)
set "list="
for /f "delims=" %%f in ('dir /b /on "!name!.part*"') do (
  if defined list (set "list=!list!+"%%f"") else (set "list="%%f"")
)
echo Joining the parts...
copy /b !list! "!name!" >nul || (echo Could not join the parts. & pause & exit /b 1)
echo Checking them...
set "want="
for /f "tokens=1" %%h in (SHA256SUMS) do set "want=%%h"
set "got="
for /f "skip=1 delims=" %%h in ('certutil -hashfile "!name!" SHA256') do if not defined got set "got=%%h"
set "got=!got: =!"
if /i not "!got!"=="!want!" (
  del "!name!"
  echo The parts don't match the checksum. One of them is probably missing or didn't download fully.
  pause & exit /b 1
)
echo Unpacking...
tar -xzf "!name!" || (echo Unpacking failed. & pause & exit /b 1)
del "!name!"
echo.
echo Done. The game is in the folder !name:.tar.gz=!. Open it and double-click gearhead.exe.
pause
