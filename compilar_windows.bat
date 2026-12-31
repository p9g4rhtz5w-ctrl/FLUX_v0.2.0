@echo off
cd /d "%~dp0"
cmake -S . -B build -A x64 || goto error
cmake --build build --config Release --parallel || goto error
echo.
echo LISTO: build\FLUX_artefacts\Release\VST3\FLUX.vst3
echo Copia esa carpeta a C:\Program Files\Common Files\VST3
pause
exit /b 0
:error
echo.
echo FALLO la compilacion. Copia el mensaje de error completo.
pause
exit /b 1
