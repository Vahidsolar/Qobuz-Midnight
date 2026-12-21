@echo off
setlocal
cd /d "%~dp0"
call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" %1 >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O1 /MT /DNOMINMAX /LD QobuzSession.cpp windowsapp.lib /link /out:QobuzSession%1.dll
if errorlevel 1 exit /b 1
if "%1"=="x64" cl /nologo /std:c++17 /utf-8 /EHsc /MT /DNOMINMAX /DTEST QobuzSession.cpp windowsapp.lib /link /out:test.exe

