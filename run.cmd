@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || exit /b 1
set "BITS=64"
set "GCCBIN="
set "TRIPLE=x86_64-w64-mingw32"
if /i "%~1"=="x86" set "BITS=32"
if /i "%~1"=="x86" set "TRIPLE=i686-w64-mingw32"
set "GOAL=run"
if /i "%~1"=="test" set "GOAL=test"
if /i "%~2"=="test" set "GOAL=test"
if /i "%~1"=="build" set "GOAL=all"
if /i "%~2"=="build" set "GOAL=all"
if /i "%~1"=="web" set "GOAL=serve"
if /i "%~1"=="web-build" set "GOAL=web"
if not exist "Makefile" goto :missing
if not exist "deps\lua-5.4.9.tar.gz" goto :missing
if not exist "deps\SDL3-devel-3.2.22-mingw.tar.gz" goto :missing
where.exe tar.exe >nul 2>nul || goto :tools

rem Reuse a supported MSYS2 toolchain when it is already installed.
if "%BITS%"=="64" if exist "C:\msys64\ucrt64\bin\gcc.exe" if exist "C:\msys64\ucrt64\bin\mingw32-make.exe" set "GCCBIN=C:\msys64\ucrt64\bin"
if "%BITS%"=="64" if exist "C:\msys64\mingw64\bin\gcc.exe" if exist "C:\msys64\mingw64\bin\mingw32-make.exe" set "GCCBIN=C:\msys64\mingw64\bin"
if defined GCCBIN goto :gcc

rem Portable LLVM-MinGW supplies both Windows targets and GNU Make.
set "PKG=llvm-mingw-20261215-ucrt-x86_64"
set "CACHE=%LOCALAPPDATA%\SweetDreamLand"
set "BIN=%CACHE%\%PKG%\bin"
set "HASH=3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797"
if exist "%CACHE%\%PKG%.ready" if exist "%BIN%\mingw32-make.exe" if exist "%BIN%\%TRIPLE%-clang.exe" goto :clang
if not exist "%CACHE%" mkdir "%CACHE%"
if not exist "%CACHE%" goto :failed
set "ARCHIVE=%CACHE%\%PKG%.zip"
if exist "%PKG%.zip" set "ARCHIVE=%CD%\%PKG%.zip"
if exist "%ARCHIVE%" goto :verify
where.exe curl.exe >nul 2>nul || goto :tools
echo First build: downloading the compiler and GNU Make from GitHub [182 MiB].
curl.exe -fL --retry 2 --connect-timeout 20 --progress-bar "https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/%PKG%.zip" -o "%ARCHIVE%.part" || goto :failed
move /Y "%ARCHIVE%.part" "%ARCHIVE%" >nul || goto :failed
:verify
echo Verifying SHA-256...
powershell.exe -NoProfile -NonInteractive -Command "if ((Get-FileHash -LiteralPath $env:ARCHIVE -Algorithm SHA256 -ErrorAction Stop).Hash -ne $env:HASH) {exit 1}" || goto :invalid
echo Extracting the compiler to "%CACHE%"...
tar.exe -xf "%ARCHIVE%" -C "%CACHE%" || goto :failed
if not exist "%BIN%\mingw32-make.exe" goto :failed
if not exist "%BIN%\%TRIPLE%-clang.exe" goto :failed
echo ok > "%CACHE%\%PKG%.ready"
:clang
set "PATH=%BIN%;%PATH%"
set "CCNAME=%TRIPLE%-clang"
set "HOST=x86_64-w64-mingw32-clang"
goto :build
:gcc
set "PATH=%GCCBIN%;%PATH%"
set "CCNAME=gcc"
set "HOST=gcc"
:build
echo Compiler: %CCNAME%. Target: %GOAL%.
mingw32-make.exe WIN=%BITS% CC=%CCNAME% HOSTCC=%HOST% %GOAL%
exit /b %errorlevel%
:missing
echo Extract the entire project ZIP and keep Makefile, run.cmd and deps together.
exit /b 1
:tools
echo Windows tar.exe and curl.exe are required. See README.md for MSYS2.
exit /b 1
:invalid
echo SHA-256 verification failed. Check or remove "%ARCHIVE%" and retry.
exit /b 1
:failed
echo Could not prepare the compiler. See README.md for offline setup or MSYS2.
exit /b 1
