@echo off
setlocal enabledelayedexpansion

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo ERROR: Visual Studio Installer ^(vswhere.exe^) not found.
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set "VSINSTALL=%%i"
)

if not defined VSINSTALL (
    echo ERROR: Visual Studio C++ x64 build tools not found.
    exit /b 1
)

call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (
    echo ERROR: Failed to initialize MSVC x64 environment.
    exit /b 1
)

if not exist build mkdir build

echo [1/4] Compiling version resource...
rc /nologo /fo build\version.res src\version.rc || exit /b 1

echo [2/4] Compiling hidapi (Windows HID backend)...
cl /nologo /c /O2 /MT /W3 /D_CRT_SECURE_NO_WARNINGS /DHID_API_NO_EXPORT_DEFINE ^
   /I third_party\hidapi ^
   /Fo:build\hid.obj ^
   third_party\hidapi\hid.c || exit /b 1

echo [3/4] Compiling Wooting RGB SDK (static)...
cl /nologo /c /O2 /MT /W3 /D_CRT_SECURE_NO_WARNINGS /DWOOTINGRGBSDK_STATIC /DHID_API_NO_EXPORT_DEFINE ^
   /I third_party\wooting-rgb-sdk /I third_party\hidapi ^
   /Fo:build\ ^
   third_party\wooting-rgb-sdk\wooting-usb.c ^
   third_party\wooting-rgb-sdk\wooting-rgb-sdk.c || exit /b 1

echo [4/4] Compiling and linking standalone CUESDK.x64_2015.dll...
cl /nologo /c /O2 /MT /EHsc /std:c++17 /W3 /DWOOTINGRGBSDK_STATIC ^
   /I third_party\wooting-rgb-sdk ^
   /Fo:build\CueToWooting.obj ^
   src\CueToWooting.cpp || exit /b 1

link /nologo /DLL /DEF:src\CUESDK.def ^
     /OUT:build\CUESDK.x64_2015.dll ^
     /IMPLIB:build\CUESDK.x64_2015.lib ^
     build\CueToWooting.obj ^
     build\wooting-rgb-sdk.obj ^
     build\wooting-usb.obj ^
     build\hid.obj ^
     build\version.res ^
     kernel32.lib || exit /b 1

copy /y build\CUESDK.x64_2015.dll CUESDK.x64_2015.dll >nul

echo.
echo SUCCESS: Built standalone CUESDK.x64_2015.dll
endlocal
