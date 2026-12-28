@echo off
setlocal
cd /d "%~dp0"
if not exist "Rat\overlay.exe" (
  echo.
  echo [RemyMaster] Rat\overlay.exe was not found here.
  echo Put this folder inside your Ratatouille game folder, then run install.bat again.
  echo.
  pause
  exit /b 1
)
if exist "_bink_proxy\binkw32.dll" (
  if not exist "Rat\binkw32_orig.dll" (
    if exist "Rat\binkw32.dll" copy /y "Rat\binkw32.dll" "Rat\binkw32_orig.dll" >nul
  )
  copy /y "_bink_proxy\binkw32.dll" "Rat\binkw32.dll" >nul
  echo [RemyMaster] HD cutscene proxy installed: Rat\binkw32.dll
) else (
  echo [RemyMaster] _bink_proxy\binkw32.dll missing - cutscene proxy not installed.
)
if not exist "Rat\thumb.png" echo [RemyMaster] WARNING: Rat\thumb.png is missing; saving profiles may fail. Restore it from your game copy.
echo [RemyMaster] Done. Start the game with RemyMaster.exe
echo.
pause
