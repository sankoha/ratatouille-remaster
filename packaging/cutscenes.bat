@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "ACTION=on"
:args
if /i "%~1"=="/off" set "ACTION=off"
if /i "%~1"=="/restore" set "ACTION=off"
if /i "%~1"=="/on" set "ACTION=on"
if /i "%~1"=="/status" set "ACTION=status"
if /i "%~1"=="/?" goto usage
shift
if not "%~1"=="" goto args

if not exist "Rat\overlay.exe" (
  echo [RemyMaster] Rat\overlay.exe was not found here. Run this inside your Ratatouille game folder.
  pause
  exit /b 1
)

if /i "%ACTION%"=="off" goto off
if /i "%ACTION%"=="status" goto status

rem ---- enable the HD cutscene proxy ----
if not exist "_bink_proxy\binkw32.dll" (
  echo [RemyMaster] _bink_proxy\binkw32.dll is missing - extract the Core pack completely first.
  goto done
)
if not exist "Rat\binkw32_orig.dll" (
  if exist "Rat\binkw32.dll" (
    fc /b "Rat\binkw32.dll" "_bink_proxy\binkw32.dll" >nul 2>&1
    if errorlevel 1 (
      copy /y "Rat\binkw32.dll" "Rat\binkw32_orig.dll" >nul
      echo [RemyMaster] Original Bink decoder backed up: Rat\binkw32_orig.dll
    )
  )
)
if exist "Rat\binkw32_orig.dll" (
  copy /y "_bink_proxy\binkw32.dll" "Rat\binkw32.dll" >nul
  echo [RemyMaster] HD cutscene proxy enabled: Rat\binkw32.dll
) else (
  echo [RemyMaster] Could not back up the original Rat\binkw32.dll - proxy not changed.
  echo             Restore the original Bink DLL through your game store / verify game files.
)
goto status

:off
if exist "Rat\binkw32_orig.dll" (
  copy /y "Rat\binkw32_orig.dll" "Rat\binkw32.dll" >nul
  echo [RemyMaster] Original Bink decoder restored. HD cutscene frames are ignored until you run "cutscenes.bat" again.
) else (
  echo [RemyMaster] No Rat\binkw32_orig.dll backup found - nothing to restore.
)
goto done

:status
echo [RemyMaster] HD cutscene status:
if exist "Rat\binkw32_orig.dll" (echo   Bink proxy       backed up ^(Rat\binkw32_orig.dll present^)) else echo   Bink proxy       no backup found
fc /b "Rat\binkw32.dll" "_bink_proxy\binkw32.dll" >nul 2>&1
if not errorlevel 1 (echo   Active decoder   RemyMaster HD cutscene proxy) else echo   Active decoder   original / other Bink DLL
if exist "_cutscenes" (
  set "CLIPS=0"
  for /d %%D in ("_cutscenes\*") do call set /a CLIPS+=1
  call echo   HD frames        _cutscenes\ found ^(%%CLIPS%% clip folders^)
) else (
  echo   HD frames        not installed - extract the optional HD-Cutscenes pack here ^(_cutscenes\^).
)
if exist "Rat\VIDEOS\NTSC\*.bik" (echo   Original .bik    found in Rat\VIDEOS\NTSC) else echo   Original .bik    none found in Rat\VIDEOS\NTSC - cutscenes need the game's own movie files.

:done
echo.
pause
exit /b 0

:usage
echo Usage: cutscenes.bat [/on ^| /off ^| /status]
echo   /on      install the HD cutscene proxy ^(default^)
echo   /off     restore the original Bink decoder ^(HD frames ignored^)
echo   /status  show proxy + HD frame pack status
exit /b 0
