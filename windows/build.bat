@echo off
rem Builds the Windows version of the dashboard with Visual Studio 2022 or newer
rem and its C++ workload, no XDK needed, and starts it.
rem   windows\build.bat          the normal one, build\Windows\ZeesDash.exe
rem   windows\build.bat Debug    with FTP commands for tests, build\Windows\ZeesDashDebug.exe

setlocal
set CONFIGURATION=%1
if "%CONFIGURATION%"=="" set CONFIGURATION=Release
set PROGRAM=ZeesDash
if /i "%CONFIGURATION%"=="Debug" set PROGRAM=ZeesDashDebug

set VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
if not exist "%VSWHERE%" (
    echo Visual Studio not found: no vswhere.exe
    exit /b 1
)
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find MSBuild\**\Bin\MSBuild.exe`) do set MSBUILD=%%i
if not defined MSBUILD (
    echo Visual Studio with the C++ tools not found
    exit /b 1
)

"%MSBUILD%" "%~dp0ZeesDashWindows.vcxproj" /nologo /m /v:minimal /p:Configuration=%CONFIGURATION% /p:Platform=Win32
if errorlevel 1 (
    echo Build failed
    exit /b 1
)

start "" "%~dp0..\build\Windows\%PROGRAM%.exe"
