@echo off
rem Build win7runtime.exe (32-bit freestanding GUI, no C runtime required on Win7).
rem Requires Zig 0.13.x.  Usage:  set ZIG=C:\path\to\zig.exe  (optional)  &&  build.cmd
setlocal
if "%ZIG%"=="" set "ZIG=zig"
set "ZIGEXE="
for /f "delims=" %%i in ('where "%ZIG%" 2^>nul') do if not defined ZIGEXE set "ZIGEXE=%%i"
if not defined ZIGEXE set "ZIGEXE=%ZIG%"
for %%i in ("%ZIGEXE%") do set "ZIGDIR=%%~dpi"
set "L=%ZIGDIR%lib\libc\include"
"%ZIGEXE%" cc -target x86-windows-gnu -Os -nostdlib -fno-stack-protector -mno-stack-arg-probe -fno-builtin ^
  -isystem "%L%\any-windows-any" -isystem "%L%\generic-mingw" -isystem "%L%\x86-windows-gnu" ^
  -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 ^
  "%~dp0win7runtime.c" "%~dp0win7runtime.rc" ^
  -lkernel32 -luser32 -ladvapi32 -lshell32 -lgdi32 ^
  -Wl,--entry=entry -Wl,--subsystem,windows -o "%~dp0win7runtime.exe"
if errorlevel 1 (echo build failed & exit /b 1)
echo built "%~dp0win7runtime.exe"
endlocal
