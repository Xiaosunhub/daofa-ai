@echo off
setlocal
set "VC=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231"
set "SDK=C:\Program Files (x86)\Windows Kits\10"
set "SDKV=10.0.26100.0"
set "INCLUDE=%VC%\include;%SDK%\Include\%SDKV%\ucrt;%SDK%\Include\%SDKV%\shared;%SDK%\Include\%SDKV%\um"
set "LIB=%VC%\lib\x64;%SDK%\Lib\%SDKV%\ucrt\x64;%SDK%\Lib\%SDKV%\um\x64"
cd /d F:\daofa-desktop-cpp20-managed

echo === COMPILE KB-ONLY (cl /std:c++17 /W4 /utf-8) ===
"%VC%\bin\Hostx64\x64\cl.exe" /nologo /std:c++17 /W4 /utf-8 /EHsc /DDAOFAI_USE_CURL_HEADERS=0 /I include build\test_kb.cpp /Fo:build\test_kb.obj /Fe:build\test_kb.exe
if %errorlevel% neq 0 (
    echo COMPILE FAILED
    exit /b %errorlevel%
)

echo.
echo === RUN ===
build\test_kb.exe
set RC=%errorlevel%
echo.
echo === COMPILE OLLAMA+OPENAI MODE (DAOFAI_KB_ONLY=0, zero-warning check) ===
"%VC%\bin\Hostx64\x64\cl.exe" /nologo /std:c++17 /W4 /utf-8 /EHsc /DDAOFAI_USE_CURL_HEADERS=0 /DDAOFAI_KB_ONLY=0 /DDAOFAI_OPENAI_API_KEY=\"ms-test\" /I include build\test_kb.cpp build\curl_stub.cpp /Fo:build\test_kb_ollama.obj /Fe:build\test_kb_ollama.exe
if %errorlevel% neq 0 (
    echo OLLAMA MODE COMPILE FAILED
    exit /b 1
)
echo ollama-mode compile ok
echo.
echo exit_code=%RC%
exit /b %RC%
