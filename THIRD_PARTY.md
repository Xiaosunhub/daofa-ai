# 第三方依赖

本项目自身只有一个头文件（`include/daofa_ai.h`）和一个网页（`web/index.html`），
第三方依赖只有一个：

| 依赖 | 用途 | 获取方式 |
| --- | --- | --- |
| libcurl | HTTP 请求（Ollama `/api/version`、`/api/chat`、`/api/pull`） | `vcpkg install curl` / 系统包管理器 / 自带任意一份 |

不依赖 Qt、不依赖窗口框架、不依赖 SQLite、不依赖 JSON 库、不依赖 OpenSSL（curl 自带）。
网页版是单文件纯原生 HTML/CSS/JS，不加载任何 CDN 或外部资源。

## 内置的 libcurl ABI 声明

`daofa_ai.h` 在没有 `<curl/curl.h>`（或 MSVC 的 CRT 缺 `<inttypes.h>`，导致 curl 头
编译不过）时，会自动改用一小段内置的 libcurl ABI 声明：只声明用到的 9 个函数与
若干 `CURLOPT_*` 选项号，不需要任何 curl 头文件，链接 libcurl 即可。

这些选项号取自 curl.h 的公开定义（`CURLOPTTYPE_LONG=0`、`OBJECTPOINT=10000`、
`FUNCTIONPOINT=20000` 加各自的序号），curl 7.x / 8.x 长期保持 ABI 稳定。
想强制使用官方头：`-DDAOFAI_USE_CURL_HEADERS=1`。

## Ollama

运行时需要本机有 Ollama 服务在跑（`http://127.0.0.1:11434`）。Ollama 是 MIT 许可，
如果要把 ollama 二进制随包一起分发，请保留上游许可声明。

模型权重不包含在本仓库中，由使用者自己通过 `ollama pull <model>` 获取，
也可由库在模型缺失时自动拉取（`DAOFAI_AUTOPULL=1`）。
