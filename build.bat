@echo off
cmake --build build %* && copy /Y "build\DepScan.exe" "." || exit /b 1