@echo off
setlocal
cd /d "%~dp0.."
python tools\local_proxy.py %*
if errorlevel 1 (
  echo.
  echo Python not found or proxy failed to start.
  echo Install Python 3, or run: python tools\local_proxy.py
  pause
)
