@echo off
rem Build the RemyMaster HD cutscene proxy (v0.10) -> build\binkw32.dll
setlocal
set "ROOT=%~dp0"
set "OUT=%TEMP%\RemyMasterBuild"
for %%I in ("%ROOT%..\..\build") do set "DST=%%~fI"
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%DST%" mkdir "%DST%"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x86 -no_logo >nul 2>&1
cd /d "%OUT%"
cl /nologo /O2 /MT /std:c++17 /EHsc /LD "%ROOT%remy_binkw32_v10.cpp" /Fe:"%OUT%\binkw32_v10.dll" /Fo:"%OUT%\binkw32_v10.obj" /link gdiplus.lib user32.lib gdi32.lib ole32.lib windowscodecs.lib
if errorlevel 1 exit /b 1
powershell -NoProfile -Command "Copy-Item -LiteralPath '%OUT%\binkw32_v10.dll' -Destination '%DST%\binkw32.dll' -Force"
if errorlevel 1 exit /b 1
echo build ok: %DST%\binkw32.dll
