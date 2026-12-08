@echo off
REM Deactivate echoing of commands to the console for cleaner output
setlocal
pushd "%~dp0"
set "BUILD_DIR=build"
set "VCPKG_TOOLCHAIN=%~dp0..\vcpkg\scripts\buildsystems\vcpkg.cmake"

echo [1/3] Configuring the project with CMake...
cmake -B "%BUILD_DIR%" -S . "-DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN%"
if %ERRORLEVEL% NEQ 0 (
    echo Error configuring CMake.
    pause
    popd
    exit /b %ERRORLEVEL%
)

echo.
echo [2/3] Building the project in Release mode...
cmake --build "%BUILD_DIR%" --config Release
if %ERRORLEVEL% NEQ 0 (
    echo Error during compilation.
    pause
    popd
    exit /b %ERRORLEVEL%
)

echo.
echo [3/3] Running the application...
"%BUILD_DIR%\Release\RT_Scheduling_Analyzer.exe"

pause
popd