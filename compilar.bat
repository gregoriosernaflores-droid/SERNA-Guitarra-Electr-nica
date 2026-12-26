@echo off
cd /d "%~dp0"
cmake -S . -B build -A x64
if errorlevel 1 goto error
cmake --build build --config Release --parallel
if errorlevel 1 goto error
echo.
echo LISTO. El plugin esta en build\Serna_artefacts\Release\VST3
pause
exit /b 0
:error
echo.
echo Hubo un error. Copia el primer mensaje que diga "error".
pause
exit /b 1
