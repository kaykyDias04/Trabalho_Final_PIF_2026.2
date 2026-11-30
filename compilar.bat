@echo off
setlocal
cd /d "%~dp0"
where gcc >nul 2>&1
if not errorlevel 1 goto gcc
where cl >nul 2>&1
if not errorlevel 1 goto msvc
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto sem_compilador
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
if not defined VSINSTALL goto sem_compilador
call "%VSINSTALL%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 exit /b 1
:msvc
cl /nologo /std:c11 /W4 /WX /utf-8 pdv.c /Fe:pdv.exe /Fo:pdv.obj
exit /b %errorlevel%
:gcc
gcc -std=c11 -Wall -Wextra -Werror -pedantic pdv.c -o pdv.exe
exit /b %errorlevel%
:sem_compilador
echo Erro: instale GCC ou Visual Studio Build Tools com ferramentas C/C++. 1>&2
exit /b 1
