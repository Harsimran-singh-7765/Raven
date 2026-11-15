@echo off
setlocal

set ROOT=%~dp0
if "%ROOT:~-1%"=="\" set ROOT=%ROOT:~0,-1%
set BIN=%ROOT%\bin

echo ========================================================
echo   Launching RAVEN 3-Terminal Cluster Demonstration
echo ========================================================
echo.
echo Starting Server in Terminal 1...
start "RAVEN Server (Terminal 1)" cmd /k "title RAVEN Server && cd /d "%ROOT%" && bin\raven_server.exe"

timeout /t 2 /nobreak >nul

echo Starting Worker in Terminal 2...
start "RAVEN Worker (Terminal 2)" cmd /k "title RAVEN Worker && cd /d "%ROOT%" && bin\raven_worker.exe"

timeout /t 2 /nobreak >nul

echo Starting Client in Terminal 3...
start "RAVEN Client (Terminal 3)" cmd /k "title RAVEN Client && cd /d "%ROOT%" && bin\raven_client.exe"

echo.
echo ========================================================
echo   All 3 terminals have been launched!
echo ========================================================

