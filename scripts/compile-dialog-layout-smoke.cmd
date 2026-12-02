@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /std:c++17 /EHsc /W4 /WX /MT /utf-8 tests\dialog-layout-smoke.cpp /FoOutput\dialog-layout-smoke.obj /FeOutput\dialog-layout-smoke.exe
if errorlevel 1 exit /b %errorlevel%
Output\dialog-layout-smoke.exe
exit /b %errorlevel%
