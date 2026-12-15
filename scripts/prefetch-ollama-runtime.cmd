@echo off
setlocal EnableExtensions EnableDelayedExpansion
set "VERSION=0.34.1"
set "SHA256=428c94622a04764b318ddf13a061898edf69e32ffa896f638ed6015fd3f33288"
set "ROOT=%~dp0.."
set "DL=%ROOT%\runtime\downloads\ollama-windows-amd64-%VERSION%.zip"
set "DEST=%ROOT%\runtime\ollama"
if not exist "%ROOT%\runtime\downloads" mkdir "%ROOT%\runtime\downloads"
if not exist "%DEST%" mkdir "%DEST%"

echo Downloading Ollama Runtime %VERSION% with resume/retry...
curl.exe --http1.1 -L -C - --retry 20 --retry-all-errors --retry-delay 3 -o "%DL%" "https://github.com/ollama/ollama/releases/download/v%VERSION%/ollama-windows-amd64.zip"
if errorlevel 1 exit /b 1

for /f "tokens=1" %%H in ('certutil -hashfile "%DL%" SHA256 ^| findstr /R /V "hash CertUtil"') do set "ACTUAL=%%H"
if /I not "!ACTUAL!"=="%SHA256%" (
  echo [ERROR] SHA256 mismatch.
  echo Expected: %SHA256%
  echo Actual:   !ACTUAL!
  exit /b 2
)

echo Extracting...
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command "Expand-Archive -LiteralPath '%DL%' -DestinationPath '%DEST%' -Force"
if errorlevel 1 exit /b 3
if not exist "%DEST%\ollama.exe" (
  echo [ERROR] ollama.exe not found after extraction.
  exit /b 4
)
echo Ollama Runtime ready: %DEST%\ollama.exe
