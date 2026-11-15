@echo off
setlocal enabledelayedexpansion

REM Ensure UCRT64 GCC is in PATH
set PATH=C:\msys64\ucrt64\bin;%PATH%

set ROOT=%~dp0
if "%ROOT:~-1%"=="\" set ROOT=%ROOT:~0,-1%

set BIN=%ROOT%\bin
if not exist "%BIN%" mkdir "%BIN%"

echo.
echo ========================================================
echo   Building RAVEN (C++17 - MSYS2 UCRT64 GCC)
echo ========================================================
echo.

set CXX=g++.exe
set CXXFLAGS=-std=c++17 -O2 -Wall -Wextra -D_WIN32_WINNT=0x0601 -static -static-libgcc -static-libstdc++
set INC_COMMON=-I"%ROOT%\common\include"

echo [1/6] Compiling Common Library...
%CXX% %CXXFLAGS% %INC_COMMON% -c "%ROOT%\common\src\socket_utils.cpp" -o "%BIN%\socket_utils.o"
if errorlevel 1 goto :fail
%CXX% %CXXFLAGS% %INC_COMMON% -c "%ROOT%\common\src\message.cpp" -o "%BIN%\message.o"
if errorlevel 1 goto :fail

echo [2/6] Building raven_server...
%CXX% %CXXFLAGS% %INC_COMMON% -I"%ROOT%\server\src" ^
    "%ROOT%\server\src\job_queue.cpp" ^
    "%ROOT%\server\src\worker_manager.cpp" ^
    "%ROOT%\server\src\protocol_parser.cpp" ^
    "%ROOT%\server\src\server.cpp" ^
    "%ROOT%\server\src\main.cpp" ^
    "%BIN%\socket_utils.o" "%BIN%\message.o" ^
    -lws2_32 -o "%BIN%\raven_server.exe"
if errorlevel 1 goto :fail

echo [3/6] Building raven_client...
%CXX% %CXXFLAGS% %INC_COMMON% -I"%ROOT%\client\src" ^
    "%ROOT%\client\src\raven_client.cpp" ^
    "%ROOT%\client\src\main.cpp" ^
    "%BIN%\socket_utils.o" "%BIN%\message.o" ^
    -lws2_32 -o "%BIN%\raven_client.exe"
if errorlevel 1 goto :fail

echo [4/6] Building raven_worker...
%CXX% %CXXFLAGS% %INC_COMMON% -I"%ROOT%\worker\src" ^
    "%ROOT%\worker\src\executor.cpp" ^
    "%ROOT%\worker\src\worker.cpp" ^
    "%ROOT%\worker\src\main.cpp" ^
    "%BIN%\socket_utils.o" "%BIN%\message.o" ^
    -lws2_32 -o "%BIN%\raven_worker.exe"
if errorlevel 1 goto :fail

echo [5/6] Building raven_security_demo...
%CXX% %CXXFLAGS% %INC_COMMON% -I"%ROOT%\security\include" ^
    "%ROOT%\security\src\dh_key_exchange.cpp" ^
    "%ROOT%\security\src\aes.cpp" ^
    "%ROOT%\security\src\rsa_auth.cpp" ^
    "%ROOT%\security\src\main.cpp" ^
    "%BIN%\socket_utils.o" "%BIN%\message.o" ^
    -lws2_32 -o "%BIN%\raven_security_demo.exe"
if errorlevel 1 goto :fail

echo [6/6] Building raven_tests...
%CXX% %CXXFLAGS% %INC_COMMON% -I"%ROOT%\server\src" -I"%ROOT%\worker\src" -I"%ROOT%\security\include" ^
    "%ROOT%\server\src\job_queue.cpp" ^
    "%ROOT%\server\src\worker_manager.cpp" ^
    "%ROOT%\worker\src\executor.cpp" ^
    "%ROOT%\security\src\dh_key_exchange.cpp" ^
    "%ROOT%\security\src\aes.cpp" ^
    "%ROOT%\security\src\rsa_auth.cpp" ^
    "%ROOT%\tests\main.cpp" ^
    "%BIN%\socket_utils.o" "%BIN%\message.o" ^
    -lws2_32 -o "%BIN%\raven_tests.exe"
if errorlevel 1 goto :fail

REM Copy DLLs and EXEs to root and bin for portable execution
copy /Y "C:\msys64\ucrt64\bin\libwinpthread-1.dll" "%BIN%\" >nul 2>&1
copy /Y "C:\msys64\ucrt64\bin\libstdc++-6.dll"    "%BIN%\" >nul 2>&1
copy /Y "C:\msys64\ucrt64\bin\libgcc_s_seh-1.dll"  "%BIN%\" >nul 2>&1

copy /Y "%BIN%\*.dll" "%ROOT%\" >nul 2>&1
copy /Y "%BIN%\*.exe" "%ROOT%\" >nul 2>&1

echo.
echo ========================================================
echo   SUCCESS! All binaries built and verified in:
echo   %BIN%
echo   and copied to root folder: %ROOT%
echo ========================================================
dir "%BIN%\*.exe"
goto :end

:fail
echo.
echo [ERROR] Build failed! Check compiler output above.
exit /b 1

:end
