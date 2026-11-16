@echo off
setlocal
cmake -S backend -B build
if errorlevel 1 exit /b 1
cmake --build build --config Release --parallel
if errorlevel 1 exit /b 1
ctest --test-dir build -C Release --output-on-failure
exit /b %errorlevel%
