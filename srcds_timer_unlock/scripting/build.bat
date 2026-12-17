@echo off
chcp 936 >nul
setlocal enabledelayedexpansion
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [ERROR] vswhere.exe not found. Please install Visual Studio Build Tools.
    exit /b 1
)

for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set "VSDIR=%%I"
)
if not defined VSDIR (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -property installationPath`) do (
        set "VSDIR=%%I"
    )
)

set "VCVARS32=%VSDIR%\VC\Auxiliary\Build\vcvars32.bat"
if not exist "%VCVARS32%" (
    echo [ERROR] vcvars32.bat not found under "%VSDIR%".
    exit /b 1
)

set "OUT_DIR=..\addons\srcds_timer_unlock"
if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

cmd /c "call "%VCVARS32%" >nul && cl /nologo /O2 /MT /W4 /EHsc /D_CRT_SECURE_NO_WARNINGS /LD srcds_timer_unlock.cpp /Fe:"%OUT_DIR%\srcds_timer_unlock.dll" /link /OPT:REF /OPT:ICF /DLL kernel32.lib"
if errorlevel 1 exit /b 1

del /q *.obj *.exp *.lib "%OUT_DIR%\*.exp" "%OUT_DIR%\*.lib" >nul 2>nul
echo Build Succeeded!
exit /b 0
