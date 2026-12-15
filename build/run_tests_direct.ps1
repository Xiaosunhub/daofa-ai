$ErrorActionPreference = 'Stop'

# 直接指定 MSVC / Windows SDK 路径，避免 DevShell 调用被安全策略拦截的 reg.exe
$root = 'F:\daofa-desktop-cpp20-managed'
$vc = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
$sdk = 'C:\Program Files (x86)\Windows Kits\10'
$sdkVer = '10.0.26100.0'

$env:INCLUDE = "$vc\include;$sdk\Include\$sdkVer\ucrt;$sdk\Include\$sdkVer\shared;$sdk\Include\$sdkVer\um"
$env:LIB = "$vc\lib\x64;$sdk\Lib\$sdkVer\ucrt\x64;$sdk\Lib\$sdkVer\um\x64"

$objDir = Join-Path $env:TEMP 'daofa_build'
if (-not (Test-Path $objDir)) { New-Item -ItemType Directory -Path $objDir -Force | Out-Null }

& "$vc\bin\Hostx64\x64\cl.exe" /nologo /std:c++17 /W4 /utf-8 /EHsc `
    /DDAOFAI_USE_CURL_HEADERS=0 /I "$root\include" `
    "$root\build\test_kb.cpp" /Fo"$objDir\test_kb.obj" /Fe:"$objDir\test_kb.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& "$objDir\test_kb.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# Ollama + OpenAI 兼容模式（DAOFAI_KB_ONLY=0，链接 curl）：验证网络路径零告警可编译
& "$vc\bin\Hostx64\x64\cl.exe" /nologo /std:c++17 /W4 /utf-8 /EHsc `
    /DDAOFAI_USE_CURL_HEADERS=0 /DDAOFAI_KB_ONLY=0 `
    /DDAOFAI_OPENAI_API_KEY='"ms-test"' `
    /I "$root\include" `
    "$root\build\test_kb.cpp" "$root\build\curl_stub.cpp" `
    /Fo"$objDir\test_kb_ollama.obj" /Fe:"$objDir\test_kb_ollama.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

exit 0
