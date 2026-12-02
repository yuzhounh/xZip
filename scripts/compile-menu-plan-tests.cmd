@echo off
setlocal
cd /d "%~dp0.."
rem **************** NanaZip Modification Start ****************
set "XZIP_VS_ROOT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "XZIP_VS_ROOT=%%I"
call "%XZIP_VS_ROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /std:c++17 /EHsc /MT /utf-8 tests\menu-plan-tests.cpp /FoOutput\menu-plan-tests.obj /FeOutput\menu-plan-tests.exe
if errorlevel 1 exit /b %errorlevel%
Output\menu-plan-tests.exe
if errorlevel 1 exit /b %errorlevel%
cl /nologo /std:c++17 /EHsc /MT /utf-8 tests\shell-menu-smoke.cpp /FoOutput\shell-menu-smoke.obj /FeOutput\shell-menu-smoke.exe
exit /b %errorlevel%
rem **************** NanaZip Modification End ****************
