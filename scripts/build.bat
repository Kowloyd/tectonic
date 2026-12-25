@echo off
rem Builds TECTON on Windows and runs the core tests.
cd /d "%~dp0\.."
cmake -B build -A x64 %* || exit /b 1
cmake --build build --config Release --parallel || exit /b 1
ctest --test-dir build -C Release --output-on-failure -E "plugin|everyparameter" || exit /b 1
echo Done: build\TECTON_artefacts\Release
