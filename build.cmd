@echo off
setlocal
cd /d "%~dp0"

where g++.exe >nul 2>&1
if errorlevel 1 if exist "C:\msys64\ucrt64\bin\g++.exe" set "PATH=C:\msys64\ucrt64\bin;%PATH%"
where g++.exe >nul 2>&1
if errorlevel 1 (
    echo MinGW-w64 g++ was not found. Add its bin folder to PATH and run build.cmd again.
    exit /b 1
)

g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -static -mwindows -s ^
    main.cpp MemorySimulator.cpp -Iraylib raylib\libraylib.a ^
    -lopengl32 -lgdi32 -lwinmm -o MemoryAllocationSimulator.exe
if errorlevel 1 exit /b 1
echo Built MemoryAllocationSimulator.exe
