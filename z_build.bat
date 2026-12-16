@echo off
setlocal
cd /D "%~dp0"

REM ///////////////////////////////////////////////////////////////////////////
REM // Set Paths
REM ///////////////////////////////////////////////////////////////////////////
if "%QTDIR%"=="" set "QTDIR=C:\Qt\6.12.1\msvc2022_64"

if not exist "%QTDIR%\lib\cmake\Qt6\Qt6Config.cmake" (
	echo Qt 6 ^(x64^) was not found in: "%QTDIR%"
	echo Please set the QTDIR environment variable to your Qt directory!
	goto BuildError
)

REM ///////////////////////////////////////////////////////////////////////////
REM // Build the binaries
REM ///////////////////////////////////////////////////////////////////////////
if exist out\x264_launcher rmdir /S /Q out\x264_launcher
if exist out\x264_launcher.zip del /F /Q out\x264_launcher.zip

cmake -S . -B obj -A x64 "-DCMAKE_PREFIX_PATH=%QTDIR%"
if errorlevel 1 goto BuildError
cmake --build obj --config Release --parallel
if errorlevel 1 goto BuildError
cmake --install obj --config Release --prefix out\x264_launcher
if errorlevel 1 goto BuildError

REM ///////////////////////////////////////////////////////////////////////////
REM // Build ZIP package
REM ///////////////////////////////////////////////////////////////////////////
powershell -NoProfile -Command "Compress-Archive -Path 'out\x264_launcher\*' -DestinationPath 'out\x264_launcher.zip'"
if errorlevel 1 goto BuildError

echo.
echo Build completed: out\x264_launcher.zip
exit /B 0

:BuildError
echo.
echo Build has failed !!!
exit /B 1
