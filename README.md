# 道法智能体 — 单文件 .h + 网页版

拷一个 `daofa_ai.h` 进工程就能用。C++17，零 Qt、零窗口、零框架、零额外文件。
**默认纯离线知识库模式**：题目**精确命中**（小题/选择/判断，答案 100% 正确），概念/开放问法**模糊检索**返回成段**详细解析**——不依赖 Ollama、不需要链接 libcurl，拷 `.h` + 两份库文件即可用。
（如需启用 Ollama 模型，编译时 `-DDAOFAI_KB_ONLY=0` 并链接 libcurl 即可。）
另附一个纯前端网页版 `web/index.html`，双击即可在浏览器里直连 Ollama 提问，或离线查内置知识库。

> **同架构英语版**：`english/` 下是「英语智能体」，复用同一套 C++ 引擎，题库 332 题 + 知识点 409 条，覆盖小学、初中、高中、大学全学段（语音/词汇/语法/句法/题型/学术技能/语言学/文学/翻译与文化），双击 `english/index.html` 即用，详见 `english/README.md`。

## 交付物

```
include/daofa_ai.h                  ← 整个库就这一个文件，拷走即用
web/index.html                      ← 网页版（单文件，无 CDN、无后端，内置两份库）
examples/demo.cpp                   ← 20 行最小 C++ 示例
knowledge/questions/daofa_bank.json ← 题目库（544 题，JSON 权威数据源，精确命中，C++ 自动加载；同名 .txt 为兼容快照）
knowledge/points/daofa_points.json  ← 知识点库（377 条，JSON 权威数据源，模糊检索+详细解析，自动加载；同名 .txt 为兼容快照）
daofa-ai.zip                        ← 上面五项 + 本 README 的分发包
CMakeLists.txt                      ← 可选，INTERFACE 库 daofa::ollama
```

## 三步接入（纯知识库模式，默认）

1. 把 `include/daofa_ai.h` 拷进 include 路径
2. 拷一份 `knowledge/questions/daofa_bank.txt` 到程序能找到的相对路径（或运行时用 `daofa::loadKnowledgeBase` 显式加载）
3. 编译：`cl /std:c++17 /EHsc app.cpp -I include`（**无需 libcurl，无需 Ollama**）

```cpp
#include "daofa_ai.h"

std::string answer = daofa::askAI("我国的根本政治制度是____");
// 命中即返回 "【知识库】[单选] 答案：A（人民代表大会制度）…"

if (daofa::isError(answer)) {
    // 未收录或题库未加载时的说明，例如 "daofa: 知识库未收录该问题。…"
}
```

就这么一步：include + 编译，别的什么都不用做。命中即标准答案，不上模型。

> 想要 Ollama 模型能力？编译时 `-DDAOFAI_KB_ONLY=0` 再链接 libcurl（`-lcurl` / `libcurl.lib`），
> 并让本机 Ollama 在跑（或让库自动拉起）。此时行为退化为「知识库优先 + Ollama 兜底」。
>
> 想用**只需 API Key 的在线大模型**（默认智谱 GLM-4.7-Flash 免费模型，也可换 DeepSeek / Z.ai / 魔搭等 OpenAI 兼容平台）？
> 编译时 `-DDAOFAI_KB_ONLY=0 -DDAOFAI_OPENAI_API_KEY="\"你的Key\""` 即可，调用顺序为
> 「知识库 → OpenAI → Ollama」，详见下方「OpenAI 兼容大模型」章节。

```bash
# 纯知识库（默认，无 libcurl）
cl /std:c++17 /EHsc app.cpp -I include
g++ -std:c++17 app.cpp -I include -o app

# 启用 Ollama（额外链接 libcurl）
cl /std:c++17 /EHsc /DDAOFAI_KB_ONLY=0 app.cpp -I include libcurl.lib
g++ -std=c++17 /DDAOFAI_KB_ONLY=0 app.cpp -I include -lcurl -o app

# CMake（默认纯知识库；启用 Ollama 时自行加 libcurl 依赖）
add_subdirectory(<本仓库路径>)
target_link_libraries(app PRIVATE daofa::ollama)
```

> 从旧版迁移：头文件由 `daofa_ollama.hpp` 改名为 `daofa_ai.h`；
> 原来的 `compat/inttypes.h` 补丁已内置，不再需要。

## 函数签名

```cpp
std::string askAI(std::string prompt);          // 默认纯知识库：题目精确答案 / 知识点详细解析
std::string askOlammaAI(std::string prompt);    // 仅 DAOFAI_KB_ONLY=0 可用；纯知识库模式下返回提示
std::string askOpenAI(std::string prompt);      // OpenAI 兼容平台（填 DAOFAI_OPENAI_API_KEY 即可，默认智谱免费模型）
bool       isError(const std::string& result);  // 返回值是不是错误说明

// —— 离线知识库（无模型也能答）——
KbResult   kbLookup(const std::string& q);      // 先精确查题目，未命中再模糊查知识点
std::string askKnowledgeBase(const std::string& q); // 命中返回标准答案/详细解析，否则错误说明
std::vector<KbSearchHit> kbSearch(const std::string& q, size_t topN); // 模糊检索多条知识点候选
bool       loadKnowledgeBase(const std::string& path);    // 显式加载题目库
bool       loadKnowledgePoints(const std::string& path);  // 显式加载知识点库
size_t     kbSize();                            // 题目数
size_t     kbPointCount();                      // 知识点数
bool       isKnowledgeBaseAnswer(const std::string&);     // 文本是否来自知识库

// —— 用户喜好（本机记录，可用于「猜你想搜」）——
void       recordKbInterest(const std::string& q, const std::string& topic = "", const std::string& category = "");
std::vector<KbPreference> kbPreferences();      // 已记录的问法 / 命中主题 / 次数 / 时间
size_t     kbPreferenceCount();
std::vector<std::string> kbSuggestQueries(size_t n = 3); // 按频次+近期排序的推荐问法
std::string kbSuggestQuery();                   // 第一条推荐，用于「猜你想搜：XX」
bool       saveKbPreferences(const std::string& path);   // 存 TSV
bool       loadKbPreferences(const std::string& path);   // 读 TSV 并合并
void       clearKbPreferences();
```

`KbResult` 关键字段：`found` / `ambiguous` / `isPoint`（true=知识点解析）/ `topic` / `category` / `answer`（题目标准答案）/ `explanation`（题目解析）/ `detail`（知识点解析）/ `formatted`。
`KbSearchHit` 字段：`score`（相似度 0~1）/ `topic` / `category` / `detail`（详细解析）。

成功：命中返回以 `【知识库】` 开头的标准答案。
失败：返回以 `daofa: ` 开头的说明，`isError()` 为 true。不会抛异常、不会崩溃。

## 离线知识库（没装模型也能答）

库内置**两份**初中《道德与法治》知识数据，网页版 `web/index.html` 已把两份都内嵌：

1. **题目库** `knowledge/questions/daofa_bank.json`（兼容快照 `daofa_bank.txt`）：544 题（368 单选 / 16 多选 / 107 判断 / 10 填空 / 43 简答），覆盖**小学道德与法治、初中七～九年级（统编版逐框）、高中思想政治（必修 1-4 + 选择性必修）、大学思政课（思修法治 / 马原 / 毛概 / 习概 / 史纲）**全学段——负责**精确命中**，给标准答案，判断题 100% 正确。JSON 结构：`{meta, questions:[{type, typeName, stem, aliases, options, answer, explanation}]}`；部分题目带 `aliases` 同义问法别名（如「我国的根本政治制度是____」→「我国的根本政治制度」）。
2. **知识点库** `knowledge/points/daofa_points.json`（兼容快照 `daofa_points.txt`）：377 条知识点——初中按统编版逐单元、逐课、逐框覆盖七～九年级全部框题（152 条）；另覆盖**小学道德与法治**（59 条，按一至六年级细化）、**高中思想政治**（92 条，必修 1-4 + 选择性必修 1-3 全覆盖）与**大学思政课**（74 条，马原/毛概/习概/思修/史纲）——负责**模糊检索**，命中后返回**成段详细解析**。JSON 结构：`{meta, points:[{topic, aliases, category, detail}]}`。

> **JSON 是权威数据源**：C++ 加载器自动识别 `.json`/`.txt`（优先 `.json`），网页注入脚本 `build/inject_kb.js` 也优先读 JSON。改库后运行 `node build/txt_to_json.js`（或反向 `json_to_txt.js`）→ `node build/inject_kb.js` 即可同步。网页「知识库」页可下载这两份 JSON。详见 `knowledge/README.md`。

**行为：** 默认「纯知识库模式」（`DAOFAI_KB_ONLY=1`），`askAI` 两步走：

- **第一步·精确题目**：输入命中题目库里的题目（含改述、贴选项乱序）→ 返回教材确定表述（前缀 `【知识库】`），不上模型、100% 正确；
- **第二步·模糊知识点**：题目没命中时，用 UTF-8 字 bigram 的 Dice 相似度 + 别名包含加权检索知识点库，取最相关的一条返回**成段详细解析**（含主题、教材分类）。
- 两者都不命中才明确返回「未收录」，**绝不编造**。全程不调用模型、不依赖 Ollama、不需要 libcurl。

判断题只对题目库做**精确匹配**，完全不参与模糊检索，因此正确率不受影响。编译 `-DDAOFAI_KB_ONLY=0` 可退回「知识库优先 + Ollama 兜底」。

```cpp
std::cout << daofa::askAI("我国的根本政治制度是____") << '\n'; // 【知识库】[单选] 答案：A…
std::cout << daofa::askAI("如何理解法治精神") << '\n';          // 【知识库】[知识点] 法治精神（九上·建设法治中国）\n法治精神是…

// 模糊检索多条候选
for (auto& h : daofa::kbSearch("民族团结", 3))
    std::cout << h.score << " " << h.topic << "：" << h.detail << '\n';

// 结构化查询（isPoint 区分题目/知识点）
daofa::KbResult r = daofa::kbLookup("宪法为什么是国家的根本法");
if (r.found && r.isPoint) std::cout << r.topic << "：" << r.formatted;
std::cout << "题目 " << daofa::kbSize() << " / 知识点 " << daofa::kbPointCount() << '\n';
```

**题目库格式**（每行一道，`|` 分隔）：

```
题型|题干[;;同义题干]|选项(用 ; 隔开，填空/判断留空)|答案|解析
C|我国的根本政治制度是____|人民代表大会制度;社会主义制度;…|A|宪法规定…
J|宪法具有最高的法律效力，是其他法律的立法基础和立法依据||对|宪法是「母法」…
```

题型 `C` 单选 · `M` 多选 · `J` 判断 · `F` 填空 · `S` 简答。题干归一化去标点/空白/题号/疑问词/判断尾词；贴选项可乱序并自动重映射答案字母。

**知识点库格式**（每行一条，`|` 分隔）：

```
主题|别名1;别名2;…|分类|详细解析
法治精神|如何理解法治精神;法治意识;法治观念|九上·建设法治中国|法治精神是人们在法治实践中形成的…
```

别名写得越多，模糊检索越容易命中。相似度阈值用 `DAOFAI_KB_MIN_SCORE` 调。两份库首用时各按常见相对路径自动加载一次，也可用 `loadKnowledgeBase(path)` / `loadKnowledgePoints(path)` 显式加载自定义库。

## 用户喜好 /「猜你想搜」

库会**只在本地**记录：问过什么、命中了哪个知识点、次数与最近时间；不联网、不上传。`askAI` / `askKnowledgeBase` / `kbSearch` 命中时自动记录，也可手动补一条：

```cpp
daofa::recordKbInterest("法治精神", "法治精神", "九上·建设法治中国");

// UI 直接填进输入框 placeholder：
std::string hint = "猜你想搜：" + daofa::kbSuggestQuery();

// 可选持久化；也可用编译宏 DAOFAI_PREF_FILE 指定后自动读取一次
daofa::saveKbPreferences("prefs.tsv");
daofa::loadKbPreferences("prefs.tsv");
```

「猜你想搜」推荐词**来自知识点库主题轮换（不是用户历史记录）**，网页端「换一换」整批轮换；本机偏好学习（`recordKbInterest` / TSV / localStorage）只用于**多候选知识点重排**，不再影响推荐词。推荐排序与历史解耦，精确题目优先级不变（判断题仍 100% 精确）。

## 输出规则：题目先答案，解析只给解析

`askAI` / `askKnowledgeBase` / 网页「知识库」Tab 统一按意图输出：

- **用户给的是题**（含 `____`、问号、疑问词、选项、开放问法如「为什么说…」）→ **先给答案，再给解析**。题目库命中时是标准答案 + 解析；知识点命中时是「答案要点 + 解析」。
- **用户明确要求解析**（含「解析 / 讲解 / 解释 / 分析一下 / 详细说明 / 只给解析」）→ **只给解析**，不回显题干、不给答案、不给主题标题。意图词会被剥离后再查库，所以「解析：我国的根本政治制度是____」仍能精确找到那道题并只返回它的解析。
- **只给一个概念**（如「法治精神」）→ 只给知识点主题 + 成段解析，不硬造答案。
- **按题型细分**：
  - **选择题（单选/多选）**：**输入里贴了 ABCD 选项**才给答案字母（按用户选项重映射），如「答案：A」+ 解析；**只给题干或下划线、没贴选项**时视为填空，**只给解析**，不给答案；
  - **判断题**给对错，如「答案：对 / 答案：错」，不出现 ABCD；
  - **填空题（下划线）**只给解析，**不给答案**（避免直接抄空）；
  - 简答题给答案要点 + 解析。
- **解析一律给详细解析**：题目命中时自动用知识点库把短解析扩写成成段「详细解析」（关联主题）；知识点命中本身就是成段详细解析。没贴选项的题只给解析时，标签显示「解析」而不是题型名。

```cpp
daofa::askAI("我国的根本政治制度是____");                       // [解析] 解析：根本制度≠… \n详细解析：人民代表大会制度是…（成段）
daofa::askAI("我国的根本政治制度是（ ）A.… B.… C.… D.…");       // [单选] 答案：A \n解析：… \n详细解析：…
daofa::askAI("解析：我国的根本政治制度是____");  // 解析：…（只给详细解析，无答案行）
daofa::askAI("我国宪法的核心价值追求是____");    // [填空] 解析：…（无答案行）
daofa::askAI("宪法具有最高的法律效力…");          // [判断] 答案：对 \n解析：… \n详细解析：…
daofa::askAI("法治精神");                        // [知识点] 法治精神 …（成段详细解析）
```

## OpenAI 兼容大模型（智谱免费 / DeepSeek 都能接）

适合不想本地部署 Ollama 的场景。默认推荐智谱 BigModel 的 **glm-4.7-flash**（官方长期标为免费模型）；
DeepSeek、Z.ai、硅基流动、魔搭以及任意 OpenAI 兼容平台也都能用，只改地址和模型名。编译：

```bat
cl /std:c++17 /W4 /utf-8 /EHsc ^
   /DDAOFAI_KB_ONLY=0 ^
   /DDAOFAI_OPENAI_API_KEY="\"你的Key\"" ^
   /DDAOFAI_OPENAI_BASE="\"https://open.bigmodel.cn/api/paas/v4\"" ^
   /DDAOFAI_OPENAI_MODEL="\"glm-4.7-flash\"" ^
   /I include demo.cpp /Fe:demo.exe

rem DeepSeek（浏览器可直接连）
rem   /DDAOFAI_OPENAI_BASE="\"https://api.deepseek.com\""
rem   /DDAOFAI_OPENAI_MODEL="\"deepseek-flash\""
rem   推理模型换成 deepseek-v4-pro
```

- `DAOFAI_OPENAI_BASE`：任意 OpenAI 兼容平台地址；默认智谱。DeepSeek 填 `https://api.deepseek.com`；Z.ai 填 `https://api.z.ai/api/paas/v4`。
- `DAOFAI_OPENAI_MODEL`：在线模型名；`DAOFAI_OPENAI_TIMEOUT_SECONDS` 默认 120 秒。
- **错误提示说人话**：Key 不对、额度不够、模型名错、平台限流、服务暂时不可用等都会翻成中文说明，不把状态码直接丢出来。网页还会自动用离线知识库兜底。
- **魔搭 ModelScope 注意**：`api-inference.modelscope.cn` 要求关联阿里云账号实名认证；未实名就换智谱或 DeepSeek。
- 调用顺序：**知识库命中直接返回（不花钱）；未命中才调在线模型**；OpenAI 失败再尝试 Ollama。
- 也可直接调用 `daofa::askOpenAI("问题")` 绕过知识库。
- 网页版：左上角「接口」切换为 **OpenAI 兼容**，DeepSeek 点一键填即可直连；智谱点「本地代理」再启动代理。Key 只存浏览器本地。
- **什么时候要本地代理**：DeepSeek 支持浏览器直连；智谱 / Z.ai 的 `POST /chat/completions` 不会正确回应浏览器跨域预检，需要跑一次零依赖代理。C++ 库不走浏览器，不需要代理：

  ```bat
  python tools/local_proxy.py
  rem 或双击 tools/start_proxy.bat
  rem 换 Z.ai：python tools/local_proxy.py --base https://api.z.ai/api/paas/v4
  ```

  代理只监听 `127.0.0.1:8787`，只转发请求并补 CORS 头，不保存 Key。模型请求失败时，网页会自动改用离线知识库回答。

## 关于 curl 头文件（仅启用 Ollama 时需要）> 纯知识库模式（`DAOFAI_KB_ONLY=1`，默认）完全不碰 curl，这一节可以忽略。

启用 Ollama（`DAOFAI_KB_ONLY=0`）时，默认包含官方 `<curl/curl.h>`。但有些 MSVC 环境的 CRT 缺 `<inttypes.h>`
（curl 头会 include 它），直接包含会报 `C1083`。此时头文件**自动切换**为内置的
libcurl ABI 声明：一个 curl 头都不用，只要链接 libcurl 即可。

两种模式都可用宏强制：`-DDAOFAI_USE_CURL_HEADERS=0`（内置）/ `=1`（官方头）。

## 调用时到底发了几次请求（仅启用 Ollama 时）

> 纯知识库模式（`DAOFAI_KB_ONLY=1`，默认）**不发任何网络请求**，只查本地的题目库 + 知识点库。

模型已经在本机时，一共两次 HTTP，没有多余确认：

```
GET  /api/version    探活（不通且 DAOFAI_AUTOSTART=1 就拉起本机 ollama serve）
POST /api/chat       直接问
```

只有 Ollama 回 `model not found` 时才补拉，拉完自动重问：

```
GET  /api/version
POST /api/chat       → 404 model "qwen3:8b" not found
POST /api/pull       流式下载，进度走 DAOFAI_PROGRESS
POST /api/chat       → 拿到答案
```

## 看下载进度

默认完全静默。在 include 之前定义 `DAOFAI_PROGRESS`：

```cpp
#define DAOFAI_PROGRESS(text) fprintf(stderr, "[daofa] %s\n", (text).c_str())
#include "daofa_ai.h"
```

输出类似：

```
[daofa] 正在拉取模型 qwen3:8b ...
[daofa] downloading 8a1b2c3d 25%
[daofa] downloading 8a1b2c3d 50%
[daofa] 模型 qwen3:8b 拉取完成。
```

## 所有可配置项（编译时宏，不用改文件）

| 宏 | 默认值 | 说明 |
| --- | --- | --- |
| `DAOFAI_KB_ONLY` | `1` | **纯知识库模式**：=1 时 `askAI` 只查离线题库，不依赖 Ollama、不链接 libcurl；=0 才启用 Ollama/curl 路径 |
| `DAOFAI_HOST` | `"127.0.0.1:11434"` | Ollama 地址（仅 `DAOFAI_KB_ONLY=0` 时生效） |
| `DAOFAI_MODEL` | `"qwen3:8b"` | 聊天模型（仅 `DAOFAI_KB_ONLY=0` 时生效） |
| `DAOFAI_SYSTEM_PROMPT` | 道法智能体人设 | 系统提示词，不需要就 `-DDAOFAI_SYSTEM_PROMPT=""` |
| `DAOFAI_ERROR_PREFIX` | `"daofa: "` | 错误返回前缀 |
| `DAOFAI_PROGRESS(text)` | 静默 | 进度输出 |
| `DAOFAI_CONNECT_TIMEOUT_SECONDS` | `5` | 连接超时（仅启用 Ollama） |
| `DAOFAI_TIMEOUT_SECONDS` | `1800` | 单次请求超时（仅启用 Ollama） |
| `DAOFAI_AUTOSTART` | `1` | 仅 `DAOFAI_KB_ONLY=0` 时生效：服务不可达自动拉起 `ollama serve`。纯知识库模式不会引入 `<windows.h>` |
| `DAOFAI_AUTOSTART_WAIT_SECONDS` | `30` | 拉起后等待就绪的时间 |
| `DAOFAI_OLLAMA_EXE` | `""` | 要启动的 ollama 路径，空则用 PATH 里的 `ollama` |
| `DAOFAI_AUTOPULL` | `1` | 模型不在本机时自动 `/api/pull` 后重问；置 0 则只提示 `ollama pull <模型>` |
| `DAOFAI_PULL_TIMEOUT_SECONDS` | `3600` | 拉取模型超时 |
| `DAOFAI_USE_CURL_HEADERS` | 自动 | 0=内置 curl 声明，1=官方 curl 头（仅启用 Ollama 时需链接 libcurl） |
| `DAOFAI_KB_FIRST` | `1` | 仅 `DAOFAI_KB_ONLY=0` 时生效：1=知识库优先（命中即返回标准答案）；置 0 退化为纯模型 |
| `DAOFAI_KB_FILE` | `""` | 题库文件路径；为空则按 `knowledge/questions/daofa_bank.txt` 等常见相对路径自动查找 |
| `DAOFAI_KB_POINT_FILE` | `""` | 知识点库路径；为空则按 `knowledge/points/daofa_points.txt` 等常见相对路径自动查找 |
| `DAOFAI_KB_MIN_SCORE` | `0.30` | 知识点模糊检索最低相似度（0~1）；调低召回更多、调高更保守 |
| `DAOFAI_KB_TOPN` | `3` | `kbSearch` 返回的最大候选数 |
| `DAOFAI_KB_PREFIX` | `"【知识库】"` | 命中知识库时返回文本的前缀，`isKnowledgeBaseAnswer` 据此判别 |
| `DAOFAI_PREF_FILE` | `""` | 用户喜好 TSV 路径；非空时首次使用偏好自动读取一次 |

例如换模型：`-DDAOFAI_MODEL="\"qwen3:14b\""`。

## 网页版

双击 `web/index.html` 即可打开，纯前端直连 Ollama，无需后端、无需构建、无需联网加载资源。

- 流式逐字显示回答，可随时停止
- 自动读取本机模型列表（`/api/tags`），可切换模型
- 模型未安装时一键 `/api/pull`，实时显示下载百分比，拉完自动重问
- 系统提示词可改，设置保存在浏览器本地
- 「知识库」Tab：离线**精确题目 + 模糊知识点**双库检索，显示答案与成段解析、收录统计，并支持导入自定义题库/知识点库文件
- 输入框提示词实时显示「猜你想搜：XX」：推荐词来自知识点库主题轮换（**不是搜索历史**），可点击填入并检索，支持「换一换」；本机偏好只用于候选重排，可「清除记录」
- 「在线问答」Tab 也同步显示同一条推荐提示；多候选知识点按偏好排序，但精确题目优先级不变
- **刷题练习 Tab**：从 501 道客观题（单选/多选/判断/填空）随机抽题，按题型筛选，作答后即时判分并给出成段「详细解析」；顶部统计累计练习数、正确率、连续答对与收藏数，进度自动保存在本机
- **我的收藏 / 错题本 Tab**：答错的题自动收进错题本，也可手动收藏；支持删除、一键导出为 `道法错题本.txt`
- **深色 / 浅色主题**：右上角按钮切换（🌙/☀️），跟随系统偏好并持久化；深色下输入框、按钮、代码块、文档、提示块文字全部适配，不再有白底浅字看不清的问题
- **Markdown 渲染**：模型返回 Markdown 时（标题、粗体/斜体、行内代码、代码块、列表、引用、链接、表格、分隔线）会在气泡里渲染成真实排版，不再显示 `**`、`#` 等原始标记；流式输出时逐帧渲染，复制/朗读取纯文本
- **消息工具条**：每条回答可「复制」「🔊 朗读」（浏览器自带语音、无需联网）、「⭐ 收藏」；输入框自动增高，`Ctrl+K` 快速回到问答框
- 「接入文档」Tab 内含 C++ 用法、编译命令、宏清单、复制按钮

以上偏好、统计、收藏、主题全部只存在浏览器 `localStorage`，不上传、不联网。

**需要允许跨域**（Ollama 服务端要求，C++ 库不受影响）：

```bash
# Windows PowerShell
$env:OLLAMA_ORIGINS="*"; ollama serve

# Windows CMD
set OLLAMA_ORIGINS=* && ollama serve

# Linux / macOS
OLLAMA_ORIGINS=* ollama serve
```

页面左上角可以改服务地址，所以也能连局域网里另一台跑 Ollama 的机器。

## C++ 标准 / 平台

- C++17 及以上
- 纯知识库模式（默认）：零外部依赖，不引入 `<windows.h>` / `<unistd.h>`，跨平台无差别
- 启用 Ollama（`DAOFAI_KB_ONLY=0`）：Windows（`<windows.h>`）/ Linux·macOS（`<unistd.h>`），自动切换
- 线程安全：知识库查询无全局可变状态，多次调用互不干扰；用户喜好是显式本地状态，可按需读写/清除

## 验证状态

本机 MSVC（`/std:c++17 /W4`）实机编译 + 运行验证：

- **纯知识库模式（默认）零告警通过，且完全不链接 libcurl**：`cl /std:c++17 /W4 /utf-8 /EHsc` 直接编译，
  不传 `curl_stub`、不链 `libcurl`，跑通全部离线单测
- **启用 Ollama 模式（`-DDAOFAI_KB_ONLY=0`）零告警通过**：内置 ABI 声明模式与官方 `<curl/curl.h>` 模式
  都编译通过，对 mock Ollama 跑通完整问答
- 离线知识库引擎（C++）44 项单测全过，含 **judge-all：107 道判断题全量往返一致（100% 正确）**：
  精确命中、选项乱序/颠倒重映射、判断题尾词、带题号/标点归一化、未收录拒答、歧义拒答、`askAI` 离线命中，
  知识点库加载、模糊命中返回详细解析、别名命中、`kbSearch` 候选降序、精确优先、无关内容拒答，
  以及用户喜好自动记录 /「猜你想搜」/ TSV 读写、答案-解析顺序、解析请求只给解析、
  题型输出规则（贴了选项的选择题才给答案字母 / 判断给对错 / 下划线与填空只给解析）
- 题库校验（Node 脚本，归一化已与 C++ `kbNormalizeStem` 同源）：题目库 544 题 0 格式错误、0 答案冲突；
  知识点库 377 条 0 错误 0 重复主题；两库均六册全部框题覆盖
- 网页检索逻辑（抽取 `web/index.html` 纯函数实跑）23 项全过，与 C++ 同源 bigram/Dice 归一化与模糊检索；
  含意图识别与输出顺序；用户喜好逻辑 10 项全过（提示词格式、学习更新、重复记录、精确优先不被干扰、偏好重排、清除恢复）
- 模型不在本机：`/api/chat` 404 → `/api/pull` 流式下载 → 重问拿到答案（仅 Ollama 模式）
- 模型已在本机：只有 `GET /api/version` + `POST /api/chat`，不查 `/api/tags`（仅 Ollama 模式）
- JSON 解析：中文、`\n`、`\t`、引号、反斜杠、emoji（UTF-16 代理对解码成 UTF-8）
- 错误路径：服务不可达、空提问、`DAOFAI_AUTOPULL=0` 时的提示文案
- `web/index.html`：JS 语法、DOM 引用、Tab 与复制按钮对应关系静态校验通过
  （本机没有浏览器自动化环境，未做浏览器实机联调）
