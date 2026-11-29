@echo off
setlocal
cd /d "%~dp0"
where g++ >nul 2>nul || (echo Instala um compilador C++ com g++ para correr este teste.& pause & exit /b 1)
g++ -std=c++14 -Wall -Wextra tests\track_world_test.cpp source\TrackWorld.cpp -o track_world_test.exe
if errorlevel 1 (echo Falhou a compilacao do teste.& pause & exit /b 1)
track_world_test.exe
pause
