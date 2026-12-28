@echo off
setlocal
cd /d "%~dp0"
if not defined VISE_SDK set "VISE_SDK=..\ModSettings\.build\sdk"
if not exist dist\plugins mkdir dist\plugins
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS exit /b 1
call "%VS%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul || exit /b 1
cl /nologo /utf-8 /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4267 /I"%VISE_SDK%" /LD hud.cpp user32.lib gdi32.lib /link /IMPLIB:hud.lib /OUT:dist\plugins\Gaugeworks.asi || exit /b 1
cl /nologo /utf-8 /std:c++17 /O2 /MT /EHsc /wd4244 /I"%VISE_SDK%" test.cpp user32.lib gdi32.lib || exit /b 1
rem Its parts side by side.
powershell -NoProfile -Command "$p = 'm','s','p','l','0','1','2','3','4','5','6','7' | %% { Start-Process .\test.exe $_ -NoNewWindow -PassThru }; $p | %% { $null = $_.Handle }; $p | %% { $_.WaitForExit() }; exit @($p | ? { $_.ExitCode }).Count" || exit /b 1
for /d %%d in (test-settings-*) do rd /s /q "%%d"
rem No INI in the zip: the plugin makes one.
del dist\plugins\Gaugeworks.ini
if not exist dist\scripts mkdir dist\scripts
copy /Y Gaugeworks.luau dist\scripts\Gaugeworks.luau || exit /b 1
copy /Y README.md dist\README.md || exit /b 1
if exist Gaugeworks.zip del Gaugeworks.zip
"%SystemRoot%\System32\tar.exe" -a -c -f Gaugeworks.zip -C dist plugins scripts README.md || exit /b 1

