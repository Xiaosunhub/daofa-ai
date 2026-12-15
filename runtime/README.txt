道法智能体 托管运行时

此目录由道法智能体自动管理（仅旧的 Ollama 模型模式会用到；默认纯知识库模式不需要）。
首次以模型模式运行时，软件会自动下载并校验官方 Ollama standalone ZIP，随后解压到 runtime/ollama/。
下载临时文件位于 runtime/downloads/，支持断点续传。
不要手工把 Ollama 安装到系统 PATH；模型模式下道法智能体会优先使用这里的托管运行时。
