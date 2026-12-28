@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "MODE=install"
set "SILENT="
:args
if /i "%~1"=="/repair" set "MODE=repair"
if /i "%~1"=="/silent" set "SILENT=1"
if /i "%~1"=="/nocutscenes" set "MODE=nocutscenes"
if /i "%~1"=="/?" goto usage
shift
if not "%~1"=="" goto args

if not exist "Rat\overlay.exe" (
  echo.
  echo [RemyMaster] Rat\overlay.exe was not found here.
  echo Put this folder inside your Ratatouille game folder, then run install.bat again.
  echo.
  if not defined SILENT pause
  exit /b 1
)

set "RC=0"
if not exist "RemyMaster.exe" (
  echo [RemyMaster] WARNING: RemyMaster.exe is missing - extract the Core pack completely.
  set "RC=1"
)
if not exist "remymaster.dll" (
  echo [RemyMaster] WARNING: remymaster.dll is missing - extract the Core pack completely.
  set "RC=1"
)

echo [RemyMaster] Checking optional packs next to the launcher:
if exist "_hd\*.dds" (echo   HD 3D textures   _hd\ found) else echo   HD 3D textures   not installed ^(_hd\ missing^) - 3D textures stay original.
if exist "_hd_2d\*.dds" (echo   HD 2D/UI plates  _hd_2d\ found) else echo   HD 2D/UI plates  not installed ^(_hd_2d\ missing^)
if exist "_extras\audio_hq\audio_hq.dat" (echo   HQ audio         _extras\audio_hq\ found) else echo   HQ audio         not installed ^(optional^)

if /i "%MODE%"=="nocutscenes" goto skip_bink

if exist "_bink_proxy\binkw32.dll" (
  if not exist "Rat\binkw32_orig.dll" (
    if exist "Rat\binkw32.dll" (
      fc /b "Rat\binkw32.dll" "_bink_proxy\binkw32.dll" >nul 2>&1
      if errorlevel 1 (
        copy /y "Rat\binkw32.dll" "Rat\binkw32_orig.dll" >nul
        echo [RemyMaster] Original Bink decoder backed up: Rat\binkw32_orig.dll
      ) else (
        echo [RemyMaster] Note: Rat\binkw32_orig.dll is missing and Rat\binkw32.dll is already the proxy.
        echo             Restore the original Bink DLL through your game store / verify game files.
      )
    )
  )
  if exist "Rat\binkw32_orig.dll" (
    copy /y "_bink_proxy\binkw32.dll" "Rat\binkw32.dll" >nul
    echo [RemyMaster] HD cutscene proxy installed: Rat\binkw32.dll
  ) else (
    echo [RemyMaster] WARNING: original Rat\binkw32.dll backup missing - the cutscene proxy was NOT changed.
    set "RC=1"
  )
) else (
  echo [RemyMaster] _bink_proxy\binkw32.dll missing - cutscene proxy not installed.
)
:skip_bink

if exist "_cutscenes" (
  echo [RemyMaster] HD cutscene frames: _cutscenes\ found ^(optional pack^).
) else (
  echo [RemyMaster] HD cutscene frames: not installed ^(optional; original videos play^).
)
if not exist "Rat\thumb.png" echo [RemyMaster] WARNING: Rat\thumb.png is missing; saving profiles may fail. Restore it from your game copy.

if defined SILENT exit /b %RC%
echo.
if /i "%MODE%"=="repair" echo [RemyMaster] Repair complete. Start the game with RemyMaster.exe
if /i not "%MODE%"=="repair" echo [RemyMaster] Done. Start the game with RemyMaster.exe
echo Tip: the launcher's "Save build report" writes RemyMaster-diagnostics.txt if you need help with an untested game build.
echo.
pause
exit /b %RC%

:usage
echo Usage: install.bat [/repair] [/nocutscenes] [/silent]
echo   /repair      re-check files and reinstall the cutscene proxy
echo   /nocutscenes keep your original Rat\binkw32.dll
echo   /silent      no pause, exit code only
exit /b 0
