@echo off
setlocal enabledelayedexpansion

REM ===========================================================================
REM  Minesweeper — MSVC Build Script
REM
REM  Uses Visual Studio 2019 BuildTools to compile into a standalone x64
REM  executable.  No CMake required.
REM
REM  Usage:  build.bat  [debug|release]
REM ===========================================================================

set BUILD_TYPE=%1
if "%BUILD_TYPE%"=="" set BUILD_TYPE=release

REM Locate Visual Studio BuildTools 2019.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VS_PATH="
if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -version "[16.0,17.0)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do (
        if not defined VS_PATH set "VS_PATH=%%i"
    )
)

REM Fallback: common locations.
if not defined VS_PATH (
    for %%d in (BuildTools Community Professional Enterprise) do (
        if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\%%d\VC\Auxiliary\Build\vcvarsall.bat" (
            set "VS_PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\2019\%%d"
        )
    )
)

if not defined VS_PATH (
    echo [ERROR] Visual Studio 2019 BuildTools not found.
    echo Install "BuildTools for Visual Studio 2019" or a full VS 2019 edition.
    exit /b 1
)

echo Using Visual Studio: %VS_PATH%

REM Set up the x64 build environment.
call "%VS_PATH%\VC\Auxiliary\Build\vcvarsall.bat" x64 > nul 2>&1
if errorlevel 1 (
    echo [ERROR] Failed to set up VS x64 environment.
    exit /b 1
)

REM Compiler and linker flags.
set "CFLAGS=/nologo /utf-8 /std:c++17 /EHsc /W4 /wd4100 /wd4458"
set "LFLAGS=user32.lib gdi32.lib comctl32.lib"

if /I "%BUILD_TYPE%"=="debug" (
    set "CFLAGS=%CFLAGS% /Od /Zi /D_DEBUG /MTd"
    set "LFLAGS=%LFLAGS% /DEBUG"
    set "OUT_DIR=build\debug"
) else (
    set "CFLAGS=%CFLAGS% /O2 /MT"
    set "OUT_DIR=build\release"
)

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

echo.
echo ========================================
echo  Building Minesweeper ^(%BUILD_TYPE%^)
echo ========================================

REM Compile each source file into individual .obj files.
echo.
echo [1/3] Compiling main.cpp...
cl.exe %CFLAGS% /Fo"%OUT_DIR%\\" /c src\main.cpp
if errorlevel 1 ( echo [ERROR] Compilation failed. & exit /b 1 )

echo [2/3] Compiling MinesweeperGame.cpp...
cl.exe %CFLAGS% /Fo"%OUT_DIR%\\" /c src\MinesweeperGame.cpp
if errorlevel 1 ( echo [ERROR] Compilation failed. & exit /b 1 )

echo [3/3] Compiling GUI.cpp...
cl.exe %CFLAGS% /Fo"%OUT_DIR%\\" /c src\GUI.cpp
if errorlevel 1 ( echo [ERROR] Compilation failed. & exit /b 1 )

REM Link everything into the final executable.
echo.
echo Linking minesweeper.exe ...
link.exe /nologo /OUT:"%OUT_DIR%\minesweeper.exe" "%OUT_DIR%\main.obj" "%OUT_DIR%\MinesweeperGame.obj" "%OUT_DIR%\GUI.obj" %LFLAGS%
if errorlevel 1 ( echo [ERROR] Linking failed. & exit /b 1 )

echo.
echo ========================================
echo  Build successful!
echo  %CD%\%OUT_DIR%\minesweeper.exe
echo ========================================
endlocal
exit /b 0
