@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /std:c++20 /EHsc /O2 /MT /utf-8 /I"Output\Objects\Release\NanaZip.Modern.FileManager\x64\Generated Files" /I"%USERPROFILE%\.nuget\packages\mile.xaml\2.5.1616\Source\Native" /I"%USERPROFILE%\.nuget\packages\mile.windows.helpers\1.0.1427\Source\Native" tests\information-rows-smoke.cpp /FoOutput\information-rows-smoke.obj /FeOutput\information-rows-smoke.exe
if errorlevel 1 exit /b %errorlevel%
Output\information-rows-smoke.exe
exit /b %errorlevel%
