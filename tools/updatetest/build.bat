@echo off
rem Makes updatetest.exe in build\obj\updatetest, and runs it (updatetest.cpp says what it checks)
setlocal
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VS=%%i
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" x86 >nul || exit /b 1
set OUT=%~dp0..\..\build\obj\updatetest
if not exist "%OUT%" mkdir "%OUT%"
cd /d "%~dp0"
rem (the manifest: without one, Windows takes a program called update or installer for one that needs an administrator)
cl /nologo /std:c++20 /EHsc /MT /O2 /W4 /WX /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I..\..\app\shared /I..\..\app\exe updatetest.cpp ..\..\app\dll\update_run.cpp ..\..\app\shared\update_check.cpp ..\..\app\shared\net.cpp "/Fo%OUT%\\" "/Fe%OUT%\updatetest.exe" /link /MANIFEST:EMBED "/MANIFESTUAC:level='asInvoker' uiAccess='false'" user32.lib || exit /b 1
"%OUT%\updatetest.exe" %*
