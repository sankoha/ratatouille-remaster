@echo off
setlocal
set "ROOT=%~dp0"
set "OUT=%TEMP%\RemyMasterBuild"
if not exist "%OUT%" mkdir "%OUT%"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x86 -no_logo >nul 2>&1
cd /d "%OUT%"
cl /nologo /O2 /MT /std:c++17 /EHsc /LD "%ROOT%remy_binkw32_v07.cpp" /Fe:"%OUT%\binkw32.dll" /Fo:"%OUT%\binkw32.obj" /link gdiplus.lib user32.lib gdi32.lib ole32.lib
if errorlevel 1 exit /b 1
echo build ok: %OUT%\binkw32.dll
