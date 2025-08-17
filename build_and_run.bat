@echo off
echo ========================================
echo Live Pothole Detection System
echo ========================================
echo.

REM Check if CMake is installed
where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo ERROR: CMake is not installed or not in PATH
    echo Please install CMake from: https://cmake.org/download/
    pause
    exit /b 1
)

REM Check if OpenCV is available
echo Checking OpenCV installation...
cmake -DCMAKE_BUILD_TYPE=Release -P cmake/FindOpenCV.cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo WARNING: OpenCV not found in standard locations
    echo Please ensure OpenCV is installed and OpenCV_DIR is set
    echo.
)

REM Create build directory
if not exist build mkdir build
cd build

echo Building standalone pothole detector...
cmake .. -DCMAKE_BUILD_TYPE=Release
if %errorlevel% neq 0 (
    echo ERROR: Failed to configure standalone detector
    pause
    exit /b 1
)

cmake --build . --config Release
if %errorlevel% neq 0 (
    echo ERROR: Failed to build standalone detector
    pause
    exit /b 1
)

echo.
echo Building web server...
cmake -f ../CMakeLists_web.txt .. -DCMAKE_BUILD_TYPE=Release
if %errorlevel% neq 0 (
    echo ERROR: Failed to configure web server
    pause
    exit /b 1
)

cmake --build . --config Release
if %errorlevel% neq 0 (
    echo ERROR: Failed to build web server
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build completed successfully!
echo ========================================
echo.
echo Available executables:
echo - bin\pothole_detector.exe (standalone detector)
echo - bin\web_server.exe (web interface server)
echo.

REM Check if user wants to run the web server
set /p choice="Do you want to start the web server now? (y/n): "
if /i "%choice%"=="y" (
    echo.
    echo Starting web server on port 8080...
    echo Open http://localhost:8080 in your browser
    echo Press Ctrl+C to stop the server
    echo.
    bin\web_server.exe 8080
) else (
    echo.
    echo To run the system later:
    echo 1. Navigate to the build\bin directory
    echo 2. Run: web_server.exe 8080
    echo 3. Open http://localhost:8080 in your browser
    echo.
)

pause
