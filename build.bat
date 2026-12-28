@echo off
setlocal
set "ROOT=%~dp0"
set "OUT=%TEMP%\RemyMasterBuild"
if not exist "%OUT%" mkdir "%OUT%"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x86 -no_logo >nul 2>&1
cd /d "%ROOT%"
echo [1/3] launcher
cl /nologo /O2 /MT /std:c++17 /EHsc /DNDEBUG /Fe:"%OUT%\RemyMaster.exe" /Fo:"%OUT%\\" "%ROOT%src\launcher\main.cpp" /link /SUBSYSTEM:WINDOWS user32.lib
if errorlevel 1 exit /b 1
echo [2/3] hook dll
cl /nologo /O2 /MT /std:c++17 /EHsc /DNDEBUG /LD /Fe:"%OUT%\remymaster.dll" /Fo:"%OUT%\\" "%ROOT%src\hook\hook.cpp" /link user32.lib d3d9.lib winmm.lib
if errorlevel 1 exit /b 1
echo [3/3] doctor
cl /nologo /O2 /MT /std:c++17 /EHsc /DNDEBUG /Fe:"%OUT%\RemyMaster-Doctor.exe" /Fo:"%OUT%\doctor_" "%ROOT%src\doctor\main.cpp" /link user32.lib
if errorlevel 1 exit /b 1
if not exist "%ROOT%build" mkdir "%ROOT%build"
powershell -NoProfile -Command "Copy-Item -LiteralPath '%OUT%\RemyMaster.exe','%OUT%\remymaster.dll','%OUT%\RemyMaster-Doctor.exe' -Destination '%ROOT%build\' -Force"
if errorlevel 1 exit /b 1
echo build ok
dir /b "%ROOT%build"
