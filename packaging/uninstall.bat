@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
set "YES="
if /i "%~1"=="/yes" set "YES=1"

if not exist "Rat\overlay.exe" (
  echo [RemyMaster] Rat\overlay.exe was not found here. Run this inside your Ratatouille game folder.
  if not defined YES pause
  exit /b 1
)

echo This removes RemyMaster from this folder:
echo   - restores the original Rat\binkw32.dll from Rat\binkw32_orig.dll
echo   - deletes RemyMaster.exe, remymaster.dll, remymaster.ini, the docs and diagnostics
echo   - deletes the _hd, _hd_2d, _extras and _bink_proxy folders
echo Your game files in Rat\ and LIBPC_Common\ and your saves are NOT touched.
if not defined YES (
  set "ANS="
  set /p "ANS=Continue? [y/N] "
  if /i not "!ANS!"=="y" exit /b 0
)

if exist "Rat\binkw32_orig.dll" (
  copy /y "Rat\binkw32_orig.dll" "Rat\binkw32.dll" >nul
  if not errorlevel 1 (
    echo [RemyMaster] Original Bink decoder restored.
    del /f /q "Rat\binkw32_orig.dll" >nul 2>&1
  ) else (
    echo [RemyMaster] WARNING: could not restore Rat\binkw32.dll - close the game and run uninstall.bat again.
    if not defined YES pause
    exit /b 1
  )
) else (
  echo [RemyMaster] No Bink backup found - Rat\binkw32.dll left unchanged.
)

set "DELCUT=N"
if not defined YES (
  set /p "DELCUT=Also delete the optional HD cutscene frames in _cutscenes (7.6 GB)? [y/N] "
)

for %%F in ("RemyMaster.exe" "remymaster.dll" "remymaster.ini" "remymaster.log" "RemyMaster-Doctor.exe" "RemyMaster-diagnostics.txt" "remymaster-art.png" "README.md" "INSTALL.md" "INSTALL.txt" "MANUAL.md" "install.bat" "cutscenes.bat") do (
  if exist "%%~F" del /f /q "%%~F" >nul 2>&1
)
for %%D in ("_hd" "_hd_2d" "_extras" "_bink_proxy") do (
  if exist "%%~D" rmdir /s /q "%%~D" >nul 2>&1
)
if /i "!DELCUT!"=="y" (
  if exist "_cutscenes" rmdir /s /q "_cutscenes" >nul 2>&1
) else (
  if exist "_cutscenes" echo [RemyMaster] _cutscenes\ kept ^(delete it by hand if you no longer want the HD cutscene frames^).
)

if exist "RemyMaster.exe" echo [RemyMaster] Some files could not be removed - close the launcher/game and delete them by hand.
if exist "remymaster.dll" echo [RemyMaster] Some files could not be removed - close the launcher/game and delete them by hand.
echo [RemyMaster] Uninstall finished. Vanilla Ratatouille is back.
echo You can delete uninstall.bat by hand.
echo.
if not defined YES pause
exit /b 0

