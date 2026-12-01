@echo off
cmake -S . -B build
if errorlevel 1 exit /b %errorlevel%
cmake --build build --config Debug
if errorlevel 1 exit /b %errorlevel%
