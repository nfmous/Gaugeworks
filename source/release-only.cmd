@echo off
setlocal
cd /d "%~dp0"
if not defined VISE_SDK set "VISE_SDK=..\ModSettings\.build\sdk"
if not exist dist\plugins mkdir dist\plugins
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS exit /b 1
call "%VS%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul || exit /b 1
cl /nologo /utf-8 /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4267 /I"%VISE_SDK%" /LD hud.cpp user32.lib gdi32.lib /link /IMPLIB:hud.lib /OUT:dist\plugins\Gaugeworks.asi || exit /b 1
