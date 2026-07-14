@echo off
set "CMAKE_ARGS="
if /I "%~1"=="-DEBUG" set "CMAKE_ARGS=-DCMAKE_BUILD_TYPE=Debug"

cmake -G Ninja -S . -B build %CMAKE_ARGS%
