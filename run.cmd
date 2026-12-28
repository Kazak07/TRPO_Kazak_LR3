@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
set "VSROOT="
for /f "usebackq delims=" %%A in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%A"
if not defined VSROOT goto missing
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -no_logo -arch=x64 -host_arch=x64
if errorlevel 1 goto missing
if not exist "build\direct" mkdir "build\direct"
cl /nologo /std:c++17 /EHsc /utf-8 /O2 /W4 /Fo"build\direct\server.obj" /Fe"build\direct\TRPO3.exe" server.cpp /link ws2_32.lib /STACK:8388608
if errorlevel 1 goto failed
copy /Y "openapi.yaml" "build\direct\openapi.yaml" >nul
if errorlevel 1 goto failed
if not exist "build\direct\swagger" mkdir "build\direct\swagger"
copy /Y "swagger\*" "build\direct\swagger\" >nul
if errorlevel 1 goto failed
"build\direct\TRPO3.exe"
if errorlevel 1 goto failed
exit /b 0
:missing
echo Please install Visual Studio with Desktop development with C++.
:failed
pause
exit /b 1
