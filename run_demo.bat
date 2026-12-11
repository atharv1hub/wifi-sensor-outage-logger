@echo off
setlocal
cd /d "%~dp0"

where py >nul 2>nul
if errorlevel 1 (
    echo Python 3.10 or newer is required. Install Python, then run this file again.
    pause
    exit /b 1
)

if not exist ".venv\Scripts\python.exe" (
    echo Creating the project environment...
    py -m venv .venv
    if errorlevel 1 goto failed
)

echo Installing or checking project packages...
.venv\Scripts\python.exe -m pip install -r requirements-project.txt
if errorlevel 1 goto failed

start "Sensor Logger API" cmd /k ".venv\Scripts\python.exe -m uvicorn server_api:app --host 127.0.0.1 --port 8000"
timeout /t 5 /nobreak >nul
start "" http://localhost:8000
.venv\Scripts\python.exe simulate_sensor.py --count 10 --interval 1
pause
exit /b 0

:failed
echo Setup failed. Check the message above, then run this file again.
pause
exit /b 1
