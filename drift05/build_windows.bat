@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul || (echo ERRO: instala o CMake e adiciona-o ao PATH.& pause & exit /b 1)
where cl >nul 2>nul || (echo ERRO: abre este ficheiro num Developer Command Prompt do Visual Studio com compilador C++ instalado.& pause & exit /b 1)
if not defined SDL2_DIR (
  echo ERRO: define SDL2_DIR para a pasta que contem SDL2Config.cmake.
  echo Exemplo: set SDL2_DIR=C:\SDL2\lib\cmake\SDL2
  echo Opcional: set SDL2_BIN=C:\SDL2\lib\x86
  pause
  exit /b 1
)
cmake -S . -B build -A Win32 -DSDL2_DIR="%SDL2_DIR%" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (echo Falhou a configuracao. Confirma SDL2 Development e OpenGL.& pause & exit /b 1)
cmake --build build --config Release
if errorlevel 1 (echo Falhou a compilacao. Consulta os erros acima.& pause & exit /b 1)
if not exist dist mkdir dist
copy /Y "build\Release\DriftRealista.exe" dist\
if defined SDL2_BIN if exist "%SDL2_BIN%\SDL2.dll" copy /Y "%SDL2_BIN%\SDL2.dll" dist\
if exist dist\assets rmdir /S /Q dist\assets
xcopy /E /I /Y assets dist\assets
copy /Y README.txt dist\LEIA-ME.txt
echo.
echo Compilacao concluida. O jogo esta em dist\DriftRealista.exe
pause
