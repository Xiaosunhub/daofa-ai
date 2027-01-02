#pragma once

/**
 * 道法智能体 —— 单文件 / header-only 的初中道德与法治知识库（C++17）
 *
 *   零 Qt、零窗口、零框架、零额外文件。对外只有 askAI() 一个函数。
 *   把这一个 .h 拷进工程就能用，唯一要做的外部动作是链接 libcurl。
 *
 *       #include "daofa_ai.h"
 *
 *       std::string answer = daofa::askAI("如何理解法治精神？");
 *       if (daofa::isError(answer)) {
 *           // 失败时 answer 里是错误原因
 *       }
 *
 *   编译：cl /std:c++17 app.cpp -I <本目录> libcurl.lib
 *         g++ -std=c++17 app.cpp -I <本目录> -lcurl
 *
 * 失败时返回以 DAOFAI_ERROR_PREFIX("daofa: ") 开头的说明，成功时返回模型原文。
 *
 * ---------------------------------------------------------------------------
 * 调用流程（模型已经 pull 在本地时，只有两次 HTTP）：
 *   1. GET /api/version 探活；不通且 DAOFAI_AUTOSTART=1 就拉起本机 ollama serve
 *   2. POST /api/chat 直接问
 *   3. 只有 Ollama 报“model not found”时才补一次 POST /api/pull（DAOFAI_AUTOPULL）
 *      ——拉完自动重问一次。也就是 ollama pull 下来之后直接问就行，
 *        库不会先查 /api/tags 确认模型清单。
 *
 * 关于 curl 头文件：
 *   默认包含官方 <curl/curl.h>。但有些 MSVC 环境的 CRT 缺 <inttypes.h>
 *   （curl 头会 include 它），直接包含会报 C1083。此时本头文件自动切换为
 *   “内置 libcurl ABI 声明”模式：一个 curl 头都不用，只要链接 libcurl 即可。
 *   常量值与官方 curl 7.x/8.x 一致且长期 ABI 稳定。
 *   想强制指定： -DDAOFAI_USE_CURL_HEADERS=0 （内置声明）/ =1 （官方头）
 *
 * 所有行为都可以用宏覆盖，不需要改这个文件：
 *   -DDAOFAI_HOST="\"127.0.0.1:11434\""
 *   -DDAOFAI_MODEL="\"qwen3:14b\""
 *   -DDAOFAI_AUTOSTART=0
 * ---------------------------------------------------------------------------
 */

#ifndef DAOFAI_HOST
#define DAOFAI_HOST "127.0.0.1:11434"
#endif

#ifndef DAOFAI_MODEL
#define DAOFAI_MODEL "qwen3:8b"
#endif

#ifndef DAOFAI_SYSTEM_PROMPT
#define DAOFAI_SYSTEM_PROMPT "你是初中《道德与法治》学习智能体，回答要准确、结构清晰、适合学生复习。"
#endif

// ------------------------------------------------------- 知识库（离线题库）
// 纯标准库实现，不引入任何外部依赖。
// 设计目标：对「小题 / 选择题 / 判断题」做精确命中，命中即返回教材确定表述，保证正确率；
//          命中不上模型；未收录明确返回「未收录」，绝不编造近似答案。

/// 是否「纯知识库模式」：默认开启（=1）。开启后 askAI 只查离线题库，完全不碰 Ollama，
/// 也不需要链接 libcurl——拷一个 .h + 一份题库即可使用。置 0 才启用 Ollama / curl 路径。
#ifndef DAOFAI_KB_ONLY
#define DAOFAI_KB_ONLY 1
#endif

/// 是否「知识库优先」：命中即返回标准答案（保证正确率），未命中再走模型。
/// 仅当 DAOFAI_KB_ONLY=0（启用 Ollama）时才有意义。
#ifndef DAOFAI_KB_FIRST
#define DAOFAI_KB_FIRST 1
#endif

/// 内置题库文件路径。为空时，会在常见相对路径里自动查找 daofa_bank.txt。
/// 也可在调用前用 daofa::loadKnowledgeBase("路径") 显式加载。
#ifndef DAOFAI_KB_FILE
#define DAOFAI_KB_FILE ""
#endif

/// 命中知识库时，返回文本的统一前缀（isKnowledgeBaseAnswer 据此判断）。
#ifndef DAOFAI_KB_PREFIX
#define DAOFAI_KB_PREFIX "【知识库】"
#endif

/// 内置知识点库文件路径。为空时，按常见相对路径自动查找 daofa_points.txt。
#ifndef DAOFAI_KB_POINT_FILE
#define DAOFAI_KB_POINT_FILE ""
#endif

/// 知识点模糊检索的最低相似度阈值（0~1）。低于此值视为未命中，避免答非所问。
/// 调低可召回更多但可能不准，调高更保守。默认 0.30。
#ifndef DAOFAI_KB_MIN_SCORE
#define DAOFAI_KB_MIN_SCORE 0.30
#endif

/// 知识点模糊检索返回的最大候选数（当前 askAI 采用第一名）。
#ifndef DAOFAI_KB_TOPN
#define DAOFAI_KB_TOPN 3
#endif

/// 用户喜好持久化文件（纯文本 TSV）。留空表示只保存在进程内存中。
/// 也可以用 saveKbPreferences(path) / loadKbPreferences(path) 手动读写。
#ifndef DAOFAI_PREF_FILE
#define DAOFAI_PREF_FILE ""
#endif

#ifndef DAOFAI_ERROR_PREFIX
#define DAOFAI_ERROR_PREFIX "daofa: "
#endif

/// 连接超时（秒）
#ifndef DAOFAI_CONNECT_TIMEOUT_SECONDS
#define DAOFAI_CONNECT_TIMEOUT_SECONDS 5
#endif

/// 单次请求超时（秒）。模型首次加载可能较久，默认给 30 分钟。
#ifndef DAOFAI_TIMEOUT_SECONDS
#define DAOFAI_TIMEOUT_SECONDS 1800
#endif

/// 服务不可达时，是否自动拉起本机 ollama serve。
/// 置 0 则完全不碰进程，也不会引入 <windows.h> / <unistd.h>。
#ifndef DAOFAI_AUTOSTART
#define DAOFAI_AUTOSTART 1
#endif

/// 自动拉起后等待服务就绪的最长时间（秒）
#ifndef DAOFAI_AUTOSTART_WAIT_SECONDS
#define DAOFAI_AUTOSTART_WAIT_SECONDS 30
#endif

/// 要启动的 ollama 可执行文件。留空则用 PATH 里的 ollama。
/// 例如 "-DDAOFAI_OLLAMA_EXE=\"runtime/ollama/ollama.exe\""
#ifndef DAOFAI_OLLAMA_EXE
#define DAOFAI_OLLAMA_EXE ""
#endif

/// 模型不在本机时是否自动 /api/pull 拉取再重试（首次要下几个 GB，默认开）。
/// 置 0 则只提示执行 ollama pull，绝不动网络下载。
#ifndef DAOFAI_AUTOPULL
#define DAOFAI_AUTOPULL 1
#endif

/// 拉取模型的超时（秒）。几百 MB 到几 GB，给足 1 小时。
#ifndef DAOFAI_PULL_TIMEOUT_SECONDS
#define DAOFAI_PULL_TIMEOUT_SECONDS 3600
#endif

// -------------------------------------------------- OpenAI 兼容接口（可选）
//
/// 只填 API Key 就能用的在线大模型（OpenAI 兼容 /chat/completions 协议），
/// 默认适配智谱 BigModel 的免费模型 glm-4.7-flash；DeepSeek、Z.ai、硅基流动、
/// 魔搭以及任意 OpenAI 兼容平台也都能用，只改 _BASE 和 _MODEL 两个宏即可。
/// 填了 DAOFAI_OPENAI_API_KEY（非空）后 askAI 的调用顺序是：知识库 → OpenAI → Ollama。
/// 失败时返回大白话说明（Key 不对 / 额度不够 / 模型名错 / 服务忙等），不丢状态码。
///
/// 编译示例（智谱，免费；Key 在 bigmodel.cn 控制台创建）：
///   cl /DDAOFAI_KB_ONLY=0 \
///      /DDAOFAI_OPENAI_API_KEY="\"你的Key\"" \
///      /DDAOFAI_OPENAI_BASE="\"https://open.bigmodel.cn/api/paas/v4\"" \
///      /DDAOFAI_OPENAI_MODEL="\"glm-4.7-flash\"" ...
///
/// DeepSeek：_BASE="https://api.deepseek.com"，_MODEL="deepseek-flash"
/// （推理模型用 deepseek-v4-pro）。魔搭 ModelScope 需先完成阿里云实名认证。
///
/// 留空（默认）则完全不编译 OpenAI 相关代码，行为与之前一致。
#ifndef DAOFAI_OPENAI_API_KEY
#define DAOFAI_OPENAI_API_KEY ""
#endif
#ifndef DAOFAI_OPENAI_BASE
#define DAOFAI_OPENAI_BASE "https://open.bigmodel.cn/api/paas/v4"
#endif
#ifndef DAOFAI_OPENAI_MODEL
#define DAOFAI_OPENAI_MODEL "glm-4.7-flash"
#endif
#ifndef DAOFAI_OPENAI_TIMEOUT_SECONDS
#define DAOFAI_OPENAI_TIMEOUT_SECONDS 120
#endif

/// 进度通知宏。拉起服务、下载模型百分比会走这里。
/// 默认静默；想看进度就在 include 之前定义成自己的输出方式：
///
///     #define DAOFAI_PROGRESS(text) fprintf(stderr, "%s\n", (text).c_str())
///     #include "daofa_ai.h"
///
#ifndef DAOFAI_PROGRESS
#define DAOFAI_PROGRESS(text) ((void)0)
#endif

// ------------------------------------------------------- libcurl 头文件策略
// 仅当 DAOFAI_KB_ONLY=0（启用 Ollama）时才需要；纯知识库模式下整段跳过，零 curl 依赖。
#if !DAOFAI_KB_ONLY
// 默认用官方头；但如果机器上根本没有 curl/curl.h，或者是 MSVC 且 CRT 缺
// <inttypes.h>（curl/system.h 会包含它，缺了直接 C1083），就自动改用内置的
// libcurl ABI 声明：一个 curl 头都不需要，链接 libcurl 即可。
#ifndef DAOFAI_USE_CURL_HEADERS
#define DAOFAI_USE_CURL_HEADERS 1
#endif

#if DAOFAI_USE_CURL_HEADERS && defined(__has_include)
#  if !__has_include(<curl/curl.h>)
#    undef DAOFAI_USE_CURL_HEADERS
#    define DAOFAI_USE_CURL_HEADERS 0
#  elif defined(_MSC_VER) && !__has_include(<inttypes.h>)
#    undef DAOFAI_USE_CURL_HEADERS
#    define DAOFAI_USE_CURL_HEADERS 0
#  endif
#endif

#if DAOFAI_USE_CURL_HEADERS
#  include <curl/curl.h>
#else
#  ifndef CURLINC_CURL_H
/*
 * 内置 libcurl ABI 声明。这些选项号来自 curl.h：
 *   CURLOPTTYPE_LONG = 0 / OBJECTPOINT = 10000 / FUNCTIONPOINT = 20000
 * curl 保证这组值跨 7.x / 8.x 稳定，因此只需链接 libcurl（静态或导入库）。
 */
typedef void CURL;
typedef int CURLcode;
struct curl_slist {
    char* data;
    struct curl_slist* next;
};

#define CURL_GLOBAL_DEFAULT     3
#define CURLE_OK                0
#define CURLINFO_RESPONSE_CODE  0x200002

#define CURLOPT_WRITEDATA       10001
#define CURLOPT_URL             10002
#define CURLOPT_POSTFIELDS      10015
#define CURLOPT_HTTPHEADER      10023
#define CURLOPT_WRITEFUNCTION   20011
#define CURLOPT_TIMEOUT         13
#define CURLOPT_POST            47
#define CURLOPT_FOLLOWLOCATION  52
#define CURLOPT_POSTFIELDSIZE   60
#define CURLOPT_CONNECTTIMEOUT  78
#define CURLOPT_HTTPGET         80
#define CURLOPT_NOSIGNAL        99

extern "C" {
CURLcode curl_global_init(long flags);
CURL* curl_easy_init(void);
CURLcode curl_easy_setopt(CURL* curl, int option, ...);
CURLcode curl_easy_perform(CURL* curl);
CURLcode curl_easy_getinfo(CURL* curl, int info, ...);
void curl_easy_cleanup(CURL* curl);
const char* curl_easy_strerror(CURLcode error);
struct curl_slist* curl_slist_append(struct curl_slist* list, const char* data);
void curl_slist_free_all(struct curl_slist* list);
}
#  endif  // CURLINC_CURL_H
#endif
#endif  // !DAOFAI_KB_ONLY

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <functional>
#include <fstream>
#include <map>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#if DAOFAI_AUTOSTART && !DAOFAI_KB_ONLY
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#endif
#endif

namespace daofa {
namespace detail {

// ---------------------------------------------------------------- 基础工具

inline std::string trim(std::string s) {
    const auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };
    while (!s.empty() && isSpace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
    while (!s.empty() && isSpace(static_cast<unsigned char>(s.back()))) s.pop_back();
    return s;
}

inline bool startsWith(const std::string& text, const std::string& prefix) {
    return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

inline void appendUtf8(std::string& out, unsigned int codePoint) {
    if (codePoint < 0x80u) {
        out += static_cast<char>(codePoint);
    } else if (codePoint < 0x800u) {
        out += static_cast<char>(0xC0u | (codePoint >> 6));
        out += static_cast<char>(0x80u | (codePoint & 0x3Fu));
    } else if (codePoint < 0x10000u) {
        out += static_cast<char>(0xE0u | (codePoint >> 12));
        out += static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu));
        out += static_cast<char>(0x80u | (codePoint & 0x3Fu));
    } else {
        out += static_cast<char>(0xF0u | (codePoint >> 18));
        out += static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu));
        out += static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu));
        out += static_cast<char>(0x80u | (codePoint & 0x3Fu));
    }
}

inline unsigned int hex4(const char* p) {
    unsigned int v = 0;
    for (int i = 0; i < 4; ++i) {
        const char c = p[i];
        v <<= 4;
        if (c >= '0' && c <= '9') v |= static_cast<unsigned int>(c - '0');
        else if (c >= 'a' && c <= 'f') v |= static_cast<unsigned int>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= static_cast<unsigned int>(c - 'A' + 10);
    }
    return v;
}

inline std::string jsonEscape(const std::string& text) {
    std::string out;
    out.reserve(text.size() + 16);
    for (const char c : text) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    static const char* digits = "0123456789abcdef";
                    out += "\\u00";
                    out += digits[(c >> 4) & 0xF];
                    out += digits[c & 0xF];
                } else {
                    out += c;
                }
        }
    }
    return out;
}

/// 不引入完整 JSON 解析器：扫描文本中所有 "key": "..." 并返回全部字符串值。
/// 对 Ollama 的响应足够——message.content、error、models[].name 都能取到。
inline std::vector<std::string> collectStringField(const std::string& json, const std::string& key) {
    std::vector<std::string> values;
    const std::string needle = "\"" + key + "\"";
    size_t pos = 0;
    while ((pos = json.find(needle, pos)) != std::string::npos) {
        size_t i = pos + needle.size();
        while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) ++i;
        if (i >= json.size() || json[i] != ':') { pos += needle.size(); continue; }
        ++i;
        while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) ++i;
        if (i >= json.size() || json[i] != '"') { pos += needle.size(); continue; }
        ++i;

        std::string value;
        while (i < json.size()) {
            const char c = json[i];
            if (c == '\\') {
                if (i + 1 >= json.size()) break;
                const char n = json[i + 1];
                switch (n) {
                    case 'n': value += '\n'; i += 2; break;
                    case 't': value += '\t'; i += 2; break;
                    case 'r': value += '\r'; i += 2; break;
                    case 'b': value += '\b'; i += 2; break;
                    case 'f': value += '\f'; i += 2; break;
                    case 'u': {
                        if (i + 6 > json.size()) { i = json.size(); break; }
                        unsigned int cp = hex4(json.data() + i + 2);
                        i += 6;
                        // 代理对：\uD8xx\uDCxx
                        if (cp >= 0xD800u && cp <= 0xDBFFu && i + 6 <= json.size() &&
                            json[i] == '\\' && json[i + 1] == 'u') {
                            const unsigned int low = hex4(json.data() + i + 2);
                            if (low >= 0xDC00u && low <= 0xDFFFu) {
                                cp = 0x10000u + ((cp - 0xD800u) << 10) + (low - 0xDC00u);
                                i += 6;
                            }
                        }
                        appendUtf8(value, cp);
                        break;
                    }
                    default: value += n; i += 2; break;
                }
                continue;
            }
            if (c == '"') break;
            value += c;
            ++i;
        }
        values.push_back(value);
        pos = i;
    }
    return values;
}

/// 扫描 "key": 123 形式的数值字段（JSON 里不带引号的数字）
inline std::vector<long long> collectNumberField(const std::string& json, const std::string& key) {
    std::vector<long long> values;
    const std::string needle = "\"" + key + "\"";
    size_t pos = 0;
    while ((pos = json.find(needle, pos)) != std::string::npos) {
        size_t i = pos + needle.size();
        while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) ++i;
        if (i >= json.size() || json[i] != ':') { pos += needle.size(); continue; }
        ++i;
        while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) ++i;

        bool negative = false;
        if (i < json.size() && (json[i] == '-' || json[i] == '+')) {
            negative = (json[i] == '-');
            ++i;
        }
        const size_t digitsBegin = i;
        long long value = 0;
        while (i < json.size() && json[i] >= '0' && json[i] <= '9') {
            value = value * 10 + (json[i] - '0');
            ++i;
        }
        if (i == digitsBegin) { pos += needle.size(); continue; }  // 不是数字，跳过
        values.push_back(negative ? -value : value);
        pos = i;
    }
    return values;
}

/// 只取第一个字符串 / 数值字段
inline std::string firstStringField(const std::string& json, const std::string& key) {
    const auto values = collectStringField(json, key);
    return values.empty() ? std::string() : values.front();
}

inline long long firstNumberField(const std::string& json, const std::string& key, long long fallback = 0) {
    const auto values = collectNumberField(json, key);
    return values.empty() ? fallback : values.front();
}

// ---------------------------------------------------------------- 知识库 JSON 解析（零依赖）
// 只用于读取本项目生成的知识库 JSON；支持对象/数组/字符串(含 \u 代理对)/数字/bool/null。
// 解析后转成原有的「行格式」文本，复用下面已验证过的检索逻辑，避免两套代码分叉。
struct JVal {
    enum Kind { Null, Bool, Num, Str, Arr, Obj } kind = Null;
    bool b = false;
    std::string str;                                     // Str 值，或 Num 的原始文本
    std::vector<JVal> arr;
    std::vector<std::pair<std::string, JVal>> obj;
    const JVal* get(const std::string& key) const {
        if (kind != Obj) return nullptr;
        for (const auto& kv : obj) if (kv.first == key) return &kv.second;
        return nullptr;
    }
};

class JParser {
public:
    explicit JParser(const std::string& s) : s_(s) {}
    JVal parse() { ws(); return value(); }
private:
    const std::string& s_;
    size_t i_ = 0;
    void ws() {
        while (i_ < s_.size() && std::isspace(static_cast<unsigned char>(s_[i_]))) ++i_;
    }
    bool lit(const char* word, size_t n) {
        if (i_ + n > s_.size() || s_.compare(i_, n, word) != 0) return false;
        i_ += n;
        return true;
    }
    JVal value() {
        ws();
        if (i_ >= s_.size()) return JVal();
        const char c = s_[i_];
        if (c == '{') return object();
        if (c == '[') return array();
        if (c == '"') { JVal v; v.kind = JVal::Str; v.str = string(); return v; }
        if (c == 't') { JVal v; v.kind = JVal::Bool; v.b = lit("true", 4); return v; }
        if (c == 'f') { JVal v; v.kind = JVal::Bool; lit("false", 5); return v; }
        if (c == 'n') { lit("null", 4); return JVal(); }
        return number();
    }
    JVal object() {
        JVal v; v.kind = JVal::Obj;
        ++i_;  // '{'
        ws();
        if (i_ < s_.size() && s_[i_] == '}') { ++i_; return v; }
        while (i_ < s_.size()) {
            ws();
            const std::string key = (i_ < s_.size() && s_[i_] == '"') ? string() : std::string();
            ws();
            if (i_ < s_.size() && s_[i_] == ':') ++i_;
            v.obj.emplace_back(key, value());
            ws();
            if (i_ < s_.size() && s_[i_] == ',') { ++i_; continue; }
            if (i_ < s_.size() && s_[i_] == '}') { ++i_; break; }
            break;
        }
        return v;
    }
    JVal array() {
        JVal v; v.kind = JVal::Arr;
        ++i_;  // '['
        ws();
        if (i_ < s_.size() && s_[i_] == ']') { ++i_; return v; }
        while (i_ < s_.size()) {
            v.arr.push_back(value());
            ws();
            if (i_ < s_.size() && s_[i_] == ',') { ++i_; continue; }
            if (i_ < s_.size() && s_[i_] == ']') { ++i_; break; }
            break;
        }
        return v;
    }
    std::string string() {
        std::string out;
        if (i_ >= s_.size() || s_[i_] != '"') return out;
        ++i_;
        while (i_ < s_.size()) {
            const char c = s_[i_++];
            if (c == '"') break;
            if (c != '\\') { out += c; continue; }
            if (i_ >= s_.size()) break;
            const char n = s_[i_++];
            switch (n) {
                case '"':  out += '"';  break;
                case '\\': out += '\\'; break;
                case '/':  out += '/';  break;
                case 'b':  out += '\b'; break;
                case 'f':  out += '\f'; break;
                case 'n':  out += '\n'; break;
                case 'r':  out += '\r'; break;
                case 't':  out += '\t'; break;
                case 'u': {
                    if (i_ + 4 > s_.size()) break;
                    unsigned int cp = hex4(s_.data() + i_);
                    i_ += 4;
                    if (cp >= 0xD800u && cp <= 0xDBFFu && i_ + 6 <= s_.size() &&
                        s_[i_] == '\\' && s_[i_ + 1] == 'u') {
                        const unsigned int lo = hex4(s_.data() + i_ + 2);
                        if (lo >= 0xDC00u && lo <= 0xDFFFu) {
                            cp = 0x10000u + ((cp - 0xD800u) << 10) + (lo - 0xDC00u);
                            i_ += 6;
                        }
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default: out += n; break;
            }
        }
        return out;
    }
    JVal number() {
        JVal v; v.kind = JVal::Num;
        const size_t begin = i_;
        while (i_ < s_.size()) {
            const char c = s_[i_];
            if ((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E') ++i_;
            else break;
        }
        if (i_ == begin) ++i_;   // 容错：跳过未知字符
        v.str = s_.substr(begin, i_ - begin);
        return v;
    }
};

inline bool looksLikeJson(const std::string& content) {
    for (const char c : content) {
        if (std::isspace(static_cast<unsigned char>(c))) continue;
        return c == '{' || c == '[';
    }
    return false;
}

/// JSON 题库 -> 行格式：题型|题干(含;;同义)|选项|答案|解析
inline std::string jsonToBankLines(const std::string& json) {
    const JVal root = JParser(json).parse();
    const JVal* qs = root.get("questions");
    if (!qs || qs->kind != JVal::Arr) return std::string();
    std::string out;
    for (const JVal& q : qs->arr) {
        const JVal* tp = q.get("type");
        const JVal* st = q.get("stem");
        const JVal* an = q.get("answer");
        if (!tp || !st || !an) continue;
        std::string stem = st->str;
        const JVal* al = q.get("aliases");
        if (al && al->kind == JVal::Arr)
            for (const JVal& a : al->arr)
                if (a.kind == JVal::Str && !a.str.empty()) stem += ";;" + a.str;
        std::string opts;
        const JVal* op = q.get("options");
        if (op && op->kind == JVal::Arr)
            for (const JVal& o : op->arr) {
                if (o.kind != JVal::Str) continue;
                if (!opts.empty()) opts += ';';
                opts += o.str;
            }
        const JVal* ex = q.get("explanation");
        const std::string expl = (ex && ex->kind == JVal::Str) ? ex->str : std::string();
        out += tp->str + "|" + stem + "|" + opts + "|" + an->str + "|" + expl + "\n";
    }
    return out;
}

/// JSON 知识点 -> 行格式：主题|别名|分类|详细解析
inline std::string jsonToPointLines(const std::string& json) {
    const JVal root = JParser(json).parse();
    const JVal* ps = root.get("points");
    if (!ps || ps->kind != JVal::Arr) return std::string();
    std::string out;
    for (const JVal& p : ps->arr) {
        const JVal* tp = p.get("topic");
        const JVal* dt = p.get("detail");
        if (!tp || !dt) continue;
        std::string aliases;
        const JVal* al = p.get("aliases");
        if (al && al->kind == JVal::Arr)
            for (const JVal& a : al->arr) {
                if (a.kind != JVal::Str) continue;
                if (!aliases.empty()) aliases += ';';
                aliases += a.str;
            }
        const JVal* ct = p.get("category");
        const std::string cat = (ct && ct->kind == JVal::Str) ? ct->str : std::string();
        out += tp->str + "|" + aliases + "|" + cat + "|" + dt->str + "\n";
    }
    return out;
}

// ---------------------------------------------------------------- HTTP
// 仅当 DAOFAI_KB_ONLY=0（启用 Ollama）时需要；纯知识库模式整段跳过，零 curl 依赖。
#if !DAOFAI_KB_ONLY

struct HttpResponse {
    long status = 0;
    std::string body;
    std::string error;

    bool isHttpOk() const { return error.empty() && status >= 200 && status < 300; }
};

inline void initCurl() {
    static const CURLcode once = curl_global_init(CURL_GLOBAL_DEFAULT);
    (void)once;
}

/// curl 写回调的数据槽：响应进 body，同时可选地按行回调（流式进度用）。
struct WriteSink {
    std::string* body = nullptr;
    const std::function<void(const std::string&)>* onLine = nullptr;
    std::string pending;
};

inline size_t writeCallback(void* contents, size_t size, size_t nmemb, void* user) {
    const size_t bytes = size * nmemb;
    auto* sink = static_cast<WriteSink*>(user);
    sink->body->append(static_cast<char*>(contents), bytes);

    if (sink->onLine) {
        sink->pending.append(static_cast<char*>(contents), bytes);
        size_t start = 0;
        for (;;) {
            const size_t newline = sink->pending.find('\n', start);
            if (newline == std::string::npos) break;
            std::string line = sink->pending.substr(start, newline - start);
            start = newline + 1;
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            if (!line.empty()) (*sink->onLine)(line);
        }
        if (start != 0) sink->pending.erase(0, start);
    }
    return bytes;
}

inline HttpResponse httpRequest(const std::string& method,
                                const std::string& url,
                                const std::string& payload = {},
                                long timeoutSeconds = DAOFAI_TIMEOUT_SECONDS,
                                const std::function<void(const std::string&)>* onLine = nullptr,
                                const std::string& extraHeader = {}) {
    initCurl();
    HttpResponse response;

    CURL* curl = curl_easy_init();
    if (!curl) {
        response.error = "libcurl 初始化失败";
        return response;
    }

    curl_slist* headers = nullptr;
    if (method == "POST") {
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(payload.size()));
    } else {
        curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
    }
    if (!extraHeader.empty()) headers = curl_slist_append(headers, extraHeader.c_str());
    if (headers) curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    WriteSink sink{&response.body, onLine, {}};
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &sink);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, static_cast<long>(DAOFAI_CONNECT_TIMEOUT_SECONDS));
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeoutSeconds);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);  // 多线程下安全
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    const CURLcode rc = curl_easy_perform(curl);
    if (rc == CURLE_OK) {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.status);
    } else {
        response.error = curl_easy_strerror(rc);
    }

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    return response;
}

inline std::string baseUrl() {
    std::string host = DAOFAI_HOST;
    if (!startsWith(host, "http://") && !startsWith(host, "https://")) host = "http://" + host;
    while (!host.empty() && host.back() == '/') host.pop_back();
    return host;
}

// ---------------------------------------------------------------- 服务探活 / 拉起

inline bool serviceAlive() {
    const HttpResponse r = httpRequest("GET", baseUrl() + "/api/version", {},
                                       DAOFAI_CONNECT_TIMEOUT_SECONDS + 3);
    return r.isHttpOk();
}

#if DAOFAI_AUTOSTART
inline bool startOllamaServe(std::string& error) {
#ifdef _WIN32
    std::string exe = DAOFAI_OLLAMA_EXE;
    if (exe.empty()) exe = "ollama";

    const std::string commandLine = exe + " serve";
    // CreateProcessW 需要可写缓冲区
    std::wstring wide(commandLine.begin(), commandLine.end());

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};

    const BOOL ok = CreateProcessW(nullptr, wide.data(), nullptr, nullptr, FALSE,
                                   CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    if (!ok) {
        error = "启动 ollama 失败（CreateProcess 错误 " + std::to_string(GetLastError()) + "）";
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);  // 不持有句柄：让它以后台常驻，父进程退出也不受影响
    return true;
#else
    signal(SIGCHLD, SIG_IGN);  // 避免僵尸进程
    const pid_t pid = fork();
    if (pid < 0) {
        error = "启动 ollama 失败（fork 失败）";
        return false;
    }
    if (pid == 0) {
        std::string exePath = DAOFAI_OLLAMA_EXE;
        if (exePath.empty()) exePath = "ollama";
        setsid();
        execlp(exePath.c_str(), exePath.c_str(), "serve", static_cast<char*>(nullptr));
        _exit(127);
    }
    return true;
#endif
}
#endif

inline bool waitForService(int timeoutSeconds) {
    for (int elapsed = 0; elapsed < timeoutSeconds; ++elapsed) {
        if (serviceAlive()) return true;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    return serviceAlive();
}

inline bool ensureService(std::string& error) {
    if (serviceAlive()) return true;

#if DAOFAI_AUTOSTART
    DAOFAI_PROGRESS(std::string("Ollama 未响应，正在启动 ") + DAOFAI_HOST " 上的 ollama serve ...");
    std::string startError;
    if (!startOllamaServe(startError)) {
        error = DAOFAI_ERROR_PREFIX "无法连接 Ollama（" DAOFAI_HOST "）且自动启动失败：" + startError +
                "。请先安装 Ollama 或手动执行 ollama serve。";
        return false;
    }
    if (waitForService(DAOFAI_AUTOSTART_WAIT_SECONDS)) {
        DAOFAI_PROGRESS(std::string("Ollama 已就绪。"));
        return true;
    }
#endif

    error = DAOFAI_ERROR_PREFIX "无法连接 Ollama（" DAOFAI_HOST "）。"
            "请先安装 Ollama，并在终端执行 ollama serve。";
    return false;
}

// ---------------------------------------------------------------- 模型

/// 本机已安装的模型名列表。只在报错路径上调用一次，用来给一句友好提示。
inline std::vector<std::string> localModelNames() {
    const HttpResponse r = httpRequest("GET", baseUrl() + "/api/tags", {}, 30);
    if (!r.isHttpOk()) return {};
    std::vector<std::string> names;
    for (const auto& name : collectStringField(r.body, "name")) {
        if (!name.empty()) names.push_back(name);
    }
    return names;
}

/// Ollama 报的这个错是不是“模型不在本机”
inline bool isModelMissingResponse(const HttpResponse& r) {
    const std::string reason = firstStringField(r.body, "error");
    if (!reason.empty()) {
        std::string lower = reason;
        for (auto& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (lower.find("not found") != std::string::npos) return true;
    }
    return r.status == 404;
}

inline std::string missingModelMessage(const std::string& model) {
    std::string message = DAOFAI_ERROR_PREFIX "本机没有模型 " + model + "，请先拉取：ollama pull " + model;
    const auto available = localModelNames();
    if (!available.empty()) {
        message += "（本机已有：";
        for (size_t i = 0; i < available.size(); ++i) {
            if (i != 0) message += "、";
            message += available[i];
        }
        message += "）";
    }
    return message;
}

/// 把失败原因翻成人话（前置声明，下面定义）。
inline std::string friendlyHttpError(int status, const std::string& serverError);

#if DAOFAI_AUTOPULL
/// POST /api/pull（流式），把进度喂给 DAOFAI_PROGRESS，拉完才返回。
inline bool pullModel(const std::string& model, std::string& error) {
    const std::string payload = "{\"model\":\"" + jsonEscape(model) + "\",\"stream\":true}";

    std::string lastStatus;
    long long lastPercent = -1;
    std::function<void(const std::string&)> onLine = [&](const std::string& line) {
        const std::string status = firstStringField(line, "status");
        const long long total = firstNumberField(line, "total", 0);
        if (total > 0) {
            const long long completed = firstNumberField(line, "completed", 0);
            const long long percent = completed * 100 / total;
            if (percent != lastPercent) {
                lastPercent = percent;
                DAOFAI_PROGRESS(status + " " + std::to_string(percent) + "%");
            }
            return;
        }
        if (!status.empty() && status != lastStatus) {
            lastStatus = status;
            DAOFAI_PROGRESS(status);
        }
    };

    DAOFAI_PROGRESS(std::string("正在拉取模型 ") + model + " ...");
    const HttpResponse r = httpRequest("POST", baseUrl() + "/api/pull", payload,
                                       DAOFAI_PULL_TIMEOUT_SECONDS, &onLine);
    if (!r.isHttpOk()) {
        const std::string serverError = firstStringField(r.body, "error");
        error = friendlyHttpError(r.status, serverError.empty() ? r.error : serverError);
        return false;
    }
    const std::string serverError = firstStringField(r.body, "error");
    if (!serverError.empty()) {
        error = serverError;
        return false;
    }
    DAOFAI_PROGRESS(std::string("模型 ") + model + " 拉取完成。");
    return true;
}
#endif

/// 组装 /api/chat 的请求体
inline std::string chatPayload(const std::string& model, const std::string& question) {
    const std::string systemPrompt = DAOFAI_SYSTEM_PROMPT;
    std::string messages = "[";
    if (!systemPrompt.empty()) {
        messages += "{\"role\":\"system\",\"content\":\"" + jsonEscape(systemPrompt) + "\"},";
    }
    messages += "{\"role\":\"user\",\"content\":\"" + jsonEscape(question) + "\"}]";
    return "{\"model\":\"" + jsonEscape(model) + "\",\"stream\":false,\"messages\":" + messages + "}";
}

/// 一次 /api/chat 的结果。done=true 时 text 是模型回答；
/// done=false 时 text 是失败原因，modelMissing 表示原因是“本机没有这个模型”。
struct ChatOutcome {
    bool done = false;
    bool modelMissing = false;
    std::string text;
};

inline ChatOutcome chatOnce(const std::string& payload) {
    ChatOutcome out;
    const HttpResponse r = httpRequest("POST", baseUrl() + "/api/chat", payload);

    if (r.isHttpOk()) {
        const auto answers = collectStringField(r.body, "content");
        if (answers.empty() || answers.front().empty()) {
            out.text = "Ollama 返回了空回答。";
            return out;
        }
        out.done = true;
        out.text = answers.front();
        return out;
    }

    out.modelMissing = isModelMissingResponse(r);
    const std::string serverError = firstStringField(r.body, "error");
    out.text = friendlyHttpError(r.status, serverError.empty() ? r.error : serverError);
    return out;
}

// ----------------------------------------------------- OpenAI 兼容接口实现

/// 是否配置了 OpenAI 兼容接口（Key 非空即视为启用）。
inline bool openaiEnabled() { return std::string(DAOFAI_OPENAI_API_KEY).size() > 0; }

/// OpenAI 兼容平台的标准地址：去尾部斜杠，并保证以 /chat/completions 结尾。
/// 智谱/Z.ai 用 /v4，魔搭用 /v1，DeepSeek 根地址补 /v1（官方也接受）。
inline std::string openaiEndpoint() {
    std::string base = DAOFAI_OPENAI_BASE;
    if (!startsWith(base, "http://") && !startsWith(base, "https://")) base = "https://" + base;
    while (!base.empty() && base.back() == '/') base.pop_back();
    if (base.size() > 17 && base.substr(base.size() - 17) == "/chat/completions") return base;
    const bool hasVersion = (base.size() >= 3 &&
                             (base.substr(base.size() - 3) == "/v1" ||
                              base.substr(base.size() - 3) == "/v4"));
    if (!hasVersion) base += "/v1";
    return base + "/chat/completions";
}

inline std::string openaiPayload(const std::string& question) {
    const std::string systemPrompt = DAOFAI_SYSTEM_PROMPT;
    std::string messages = "[";
    if (!systemPrompt.empty()) {
        messages += "{\"role\":\"system\",\"content\":\"" + jsonEscape(systemPrompt) + "\"},";
    }
    messages += "{\"role\":\"user\",\"content\":\"" + jsonEscape(question) + "\"}]";
    return "{\"model\":\"" + jsonEscape(DAOFAI_OPENAI_MODEL) +
           "\",\"stream\":false,\"messages\":" + messages + "}";
}

/// 把平台状态码/英文报错翻成学生能看懂的话，不把数字码直接丢给用户。
inline std::string friendlyHttpError(int status, const std::string& serverError) {
    std::string lower = serverError;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    auto ascii = [&](const char* needle) { return lower.find(needle) != std::string::npos; };
    auto text = [&](const char* needle) { return serverError.find(needle) != std::string::npos; };

    if (status == 0 || !serverError.empty() && ascii("could not") && ascii("connect"))
        return "连不上模型服务，请检查网络、接口地址，或先启动本地代理。";
    if (status == 401 || ascii("unauthorized") || ascii("invalid") && ascii("key") ||
        text("令牌") || text("鉴权"))
        return "API Key 不对或已经过期，请到平台控制台重新复制一个。";
    if (status == 402 || ascii("insufficient") || ascii("balance") || ascii("quota") ||
        ascii("credit") || text("余额") || text("额度") || text("欠费"))
        return "账户余额或免费额度不够了，请先查看平台控制台。";
    if (status == 403 || ascii("forbidden") || ascii("permission") || ascii("real-name") ||
        ascii("real_name") || ascii("real name") || text("实名"))
        return "这个平台要求账号先完成认证或开通权限，换一个你已可用的模型也能用。";
    if (status == 404 || ascii("not found") || ascii("model not") || text("模型") && text("不存在"))
        return "接口地址或模型名写错了，请检查后重试。";
    if (status == 429 || ascii("rate limit") || ascii("too many requests") || text("限流"))
        return "问得太快被平台限流了，稍后再试就行。";
    if (status == 408 || status == 504 || ascii("timeout") || ascii("timed out") || text("超时"))
        return "模型响应超时了，请稍后再试。";
    if (status >= 500)
        return "模型服务这会儿不太稳定，这是服务方的问题，稍后再试即可。";
    return "模型没能回答这次请求，请检查接口地址、模型名和 Key。";
}

inline ChatOutcome openaiOnce(const std::string& payload) {
    ChatOutcome out;
    const HttpResponse r = httpRequest("POST", openaiEndpoint(), payload,
                                       DAOFAI_OPENAI_TIMEOUT_SECONDS, nullptr,
                                       "Authorization: Bearer " DAOFAI_OPENAI_API_KEY);
    if (!r.isHttpOk()) {
        std::string serverError = firstStringField(r.body, "message");
        if (serverError.empty()) serverError = firstStringField(r.body, "error");
        out.text = friendlyHttpError(r.status, serverError.empty() ? r.error : serverError);
        return out;
    }
    // OpenAI 响应结构：choices[0].message.content。collectStringField 会取到
    // 所有 content 字段，其中第一个通常就是 assistant 的回答（system 内容不回显）。
    const auto answers = collectStringField(r.body, "content");
    if (answers.empty() || answers.front().empty()) {
        out.text = "模型返回了空回答。";
        return out;
    }
    out.done = true;
    out.text = answers.front();
    return out;
}

#endif  // !DAOFAI_KB_ONLY

// ---------------------------------------------------------------- 知识库引擎
// 精确命中：题干归一化后做哈希索引；同一归一化题干若对应多个不同答案则视为歧义并拒答。
// 选择题（C/M）支持「贴选项后按内容重映射答案字母」，无论用户给的选项顺序怎样都能答对。

struct KbEntry {
    char type = 0;                                  // C/M/J/F/S
    std::string stem;                               // 原始题干（用于展示）
    std::vector<std::string> options;               // 选择题选项（原始文本，仅 C/M）
    std::string answer;                             // C=单字母；M=字母组合；J=对/错；F/S=答案文本
    std::string explanation;                        // 解析（可空）
};

struct KbStore {
    std::unordered_map<std::string, std::vector<KbEntry>> index; // 归一化题干 -> 条目
    size_t questionCount = 0;                       // 已收录题目数（含同义题干算一题）
    bool loadAttempted = false;
};

inline KbStore& kbStore() {
    static KbStore s;
    return s;
}

/// 按单字符分隔切片（保留空段，便于解析 "A||B" 这种空字段）
inline std::vector<std::string> kbSplitFields(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

/// 按子串分隔切片（用于 ";;" 同义题干）
inline std::vector<std::string> kbSplitSub(const std::string& s, const std::string& sep) {
    std::vector<std::string> out;
    std::string cur;
    size_t i = 0;
    while (i < s.size()) {
        if (s.compare(i, sep.size(), sep) == 0) { out.push_back(cur); cur.clear(); i += sep.size(); }
        else { cur += s[i]; ++i; }
    }
    out.push_back(cur);
    return out;
}

/// 解码一个 UTF-8 码点；adv 返回消耗的字节数。
inline unsigned int kbUtf8Decode(const char* p, size_t n, size_t& adv) {
    const unsigned char c = static_cast<unsigned char>(p[0]);
    if (c < 0x80u) { adv = 1; return c; }
    if ((c >> 5) == 0x6) { adv = 2; unsigned int v = c & 0x1Fu; if (n >= 2) v = (v << 6) | (static_cast<unsigned char>(p[1]) & 0x3Fu); return v; }
    if ((c >> 4) == 0xE) { adv = 3; unsigned int v = c & 0x0Fu; if (n >= 3) v = (v << 12) | ((static_cast<unsigned char>(p[1]) & 0x3Fu) << 6) | (static_cast<unsigned char>(p[2]) & 0x3Fu); return v; }
    if ((c >> 3) == 0x1E) { adv = 4; unsigned int v = c & 0x07u; if (n >= 4) v = (v << 18) | ((static_cast<unsigned char>(p[1]) & 0x3Fu) << 12) | ((static_cast<unsigned char>(p[2]) & 0x3Fu) << 6) | (static_cast<unsigned char>(p[3]) & 0x3Fu); return v; }
    adv = 1; return c;
}

/// 这个码点要不要从归一化结果里剔除（空白、中英文标点；keepAlnum=false 时连字母数字也剔除）。
inline bool kbIsJunk(unsigned int cp, bool keepAlnum) {
    if (cp <= 0x20u) return true;                                   // 控制字符 + 空格
    if (cp == 0xA0u || cp == 0x3000u) return true;                  // 不换行空格 + 全角空格
    if (!keepAlnum) {
        if (cp >= 'A' && cp <= 'Z') return true;
        if (cp >= 'a' && cp <= 'z') return true;
        if (cp >= '0' && cp <= '9') return true;
    }
    switch (cp) {
        case '!': case '"': case '#': case '$': case '%': case '&':
        case '\'': case '(': case ')': case '*': case '+': case ',':
        case '-': case '.': case '/': case ':': case ';': case '<':
        case '=': case '>': case '?': case '@': case '[': case '\\':
        case ']': case '^': case '_': case '`': case '{': case '|':
        case '}': case '~':
        case 0x3002: case 0xFF0C: case 0x3001: case 0xFF1F: case 0xFF01:
        case 0xFF1B: case 0xFF1A: case 0x201C: case 0x201D: case 0x2018:
        case 0x2019: case 0xFF08: case 0xFF09: case 0x3010: case 0x3011:
        case 0x300A: case 0x300B: case 0x3008: case 0x3009: case 0x300C:
        case 0x300D: case 0x300E: case 0x300F: case 0x2026: case 0x2014:
        case 0xFF5E: case 0xB7: case 0x2013: case 0x2015:
            return true;
        default:
            return false;
    }
}

inline std::string kbNormalizeCore(const std::string& s, bool keepAlnum) {
    std::string out;
    out.reserve(s.size());
    const size_t n = s.size();
    size_t k = 0;
    while (k < n) {
        size_t adv = 0;
        const unsigned int cp = kbUtf8Decode(s.data() + k, n - k, adv);
        if (kbIsJunk(cp, keepAlnum)) { k += adv; continue; }
        appendUtf8(out, cp);
        k += adv;
    }
    return out;
}

/// 题干归一化：去空白、去标点、去疑问/填空词，使「同一道题的不同说法」能精确命中。
/// 纯中文题干按原逻辑剔除字母数字（兼容道法题库）；含英文字母的题干（英语题库）保留字母数字并忽略大小写。
inline std::string kbNormalizeStem(const std::string& s) {
    bool hasAsciiLetter = false;
    for (char c : s) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) { hasAsciiLetter = true; break; }
    }
    std::string out = kbNormalizeCore(s, /*keepAlnum=*/hasAsciiLetter);
    if (hasAsciiLetter) {
        for (char& c : out) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    // 去掉疑问 / 填空词（使「X 是什么」与「X 是 ____」等价）
    static const char* particles[] = {"____", "什么", "怎么", "怎样", "如何", "为何",
                                      "为什么", "为啥", "哪些", "多少", "几", nullptr};
    for (int p = 0; particles[p]; ++p) {
        const std::string w(particles[p]);
        if (w.empty()) continue;
        size_t pos = 0;
        while ((pos = out.find(w, pos)) != std::string::npos) out.erase(pos, w.size());
    }
    // 去掉末尾的确认性词语（判断题常带「对吗 / 是否正确」等）
    static const char* tails[] = {"是否正确", "是不是", "对吗", "错吗", "吗", "呢", "对", "错", nullptr};
    for (int t = 0; tails[t]; ++t) {
        const std::string w(tails[t]);
        if (w.empty()) continue;
        if (out.size() >= w.size() && out.compare(out.size() - w.size(), w.size(), w) == 0)
            out.erase(out.size() - w.size(), w.size());
    }
    // 去掉末尾的「的有 / 的是」（兼容「…有哪些」与「…的是」两种问法）
    if (out.size() >= 4 && out.compare(out.size() - 4, 4, "的有") == 0) out.erase(out.size() - 4, 4);
    if (out.size() >= 4 && out.compare(out.size() - 4, 4, "的是") == 0) out.erase(out.size() - 4, 4);
    return out;
}

/// 选项文本归一化（保留字母数字，仅去空白与标点）。
inline std::string kbNormalizeOption(const std::string& s) {
    return kbNormalizeCore(s, /*keepAlnum=*/true);
}

/// 从用户提问里分离「题干」与「选项」。命中选项标号（A. / A、 / (A) / （A） 等）则拆分，
/// 否则整体作为题干返回。返回是否检测到了选项。
inline bool kbSplitStemAndOptions(const std::string& text, std::string& stem,
                                  std::map<char, std::string>& options) {
    static const char* delims = ".,、．:：)]）";
    const size_t n = text.size();
    size_t i = 0;
    bool found = false;
    size_t optionsStart = n;

    auto isLabel = [&](size_t pos, char& letter, size_t& after) -> bool {
        if (text[pos] >= 'A' && text[pos] <= 'D') {
            size_t j = pos + 1;
            while (j < n && (text[j] == ' ' || text[j] == '\t')) ++j;
            if (j < n && std::strchr(delims, text[j]) != nullptr) {
                letter = text[pos]; after = j + 1; return true;
            }
        } else if (text[pos] == '(' || text[pos] == '（') {
            if (pos + 1 < n && text[pos + 1] >= 'A' && text[pos + 1] <= 'D') {
                size_t j = pos + 2;
                while (j < n && (text[j] == ' ' || text[j] == '\t')) ++j;
                if (j < n && (text[j] == ')' || text[j] == '）')) {
                    letter = text[pos + 1]; after = j + 1; return true;
                }
            }
        }
        return false;
    };

    while (i < n) {
        char letter = 0;
        size_t after = i;
        if (isLabel(i, letter, after)) {
            if (!found) { found = true; optionsStart = i; }
            size_t start = after;
            size_t end = n;
            size_t k = after;
            while (k < n) {
                char nl = 0; size_t na = k;
                if (isLabel(k, nl, na)) { end = k; break; }
                ++k;
            }
            options[letter] = kbNormalizeOption(text.substr(start, end - start));
            i = end;
        } else {
            ++i;
        }
    }

    stem = found ? text.substr(0, optionsStart) : text;
    return found;
}

struct KbResult {
    bool found = false;
    bool ambiguous = false;
    bool isPoint = false;      // true=命中知识点(返回详细解析)；false=命中题目(返回答案)
    double score = 0.0;        // 知识点模糊命中时的相似度(0~1)，题目精确命中为 1
    std::string topic;         // 知识点主题（仅 isPoint）
    std::string category;      // 知识点分类（仅 isPoint）
    std::string answer;        // 题目标准答案（仅题目命中，已按用户选项重映射）
    std::string explanation;   // 题目解析文本（仅题目命中）
    std::string detail;        // 知识点详细解析（仅 isPoint）
    std::string pointTopic;    // 题目命中时关联到的知识点主题（用于详细解析扩写）
    std::string pointDetail;   // 题目命中时关联到的知识点成段详细解析
    std::string formatted;     // 命中时：以 DAOFAI_KB_PREFIX 开头的标准答案/解析文本
};

/// 把选择题答案按用户提供的选项内容重映射字母（选项顺序不同时仍能答对）。
inline std::string kbRemapAnswer(const KbEntry& e, const std::map<char, std::string>& userOpts) {
    if (userOpts.empty()) return e.answer;
    std::map<std::string, char> bankTextToLetter;
    for (const auto& kv : userOpts) bankTextToLetter[kv.second] = kv.first;
    std::string out;
    for (char a : e.answer) {
        const int idx = a - 'A';
        if (idx >= 0 && idx < static_cast<int>(e.options.size())) {
            const std::string bo = kbNormalizeOption(e.options[idx]);
            auto it = bankTextToLetter.find(bo);
            out += (it != bankTextToLetter.end()) ? it->second : a;
        } else {
            out += a;
        }
    }
    return out;
}

inline std::string kbFormatAnswer(const KbEntry& e, const std::map<char, std::string>& userOpts) {
    std::string out = DAOFAI_KB_PREFIX;
    // 用户没贴选项的选择题按填空处理，只给解析，标签也不能再写「单选/多选」。
    const bool userGaveOpts = !userOpts.empty();
    const char* label = "";
    switch (e.type) {
        case 'C': label = userGaveOpts ? "[单选]" : "[解析]"; break;
        case 'M': label = userGaveOpts ? "[多选]" : "[解析]"; break;
        case 'J': label = "[判断]"; break;
        case 'F': label = "[填空]"; break;
        case 'S': label = "[简答]"; break;
        default:  label = ""; break;
    }
    out += label;

    // 填空题（下划线）：只给解析，不给答案。
    if (e.type == 'F') {
        out += " 解析：";
        out += e.explanation.empty() ? std::string("该题暂无解析。") : e.explanation;
        return out;
    }

    // 选择题：只有用户在输入里提供了 ABCD 选项才给答案字母；
    // 只给题干/下划线而未提供选项时，按填空处理，只给解析。
    if ((e.type == 'C' || e.type == 'M') && !userGaveOpts) {
        out += " 解析：";
        out += e.explanation.empty() ? std::string("该题暂无解析。") : e.explanation;
        return out;
    }

    out += " 答案：";

    if (e.type == 'C' || e.type == 'M') {
        // 用户提供了选项：按用户选项重映射后展示答案字母。
        const std::string ans = kbRemapAnswer(e, userOpts);
        out += ans;
    } else {
        out += e.answer;   // J=对/错；S=答案文本
    }

    if (!e.explanation.empty()) out += "\n解析：" + e.explanation;
    return out;
}

/// 精确查询题目：命中返回标准答案；同题干多答案视为歧义；未收录返回 found=false。
/// 注意：本题目精确匹配不参与模糊检索，保证判断题等小题 100% 正确。
inline KbResult kbLookupExact(const std::string& question) {
    KbResult res;
    const KbStore& store = kbStore();
    if (store.index.empty()) return res;

    std::string stem;
    std::map<char, std::string> userOpts;
    kbSplitStemAndOptions(question, stem, userOpts);

    const std::string key = kbNormalizeStem(stem);
    if (key.empty()) return res;

    auto it = store.index.find(key);
    if (it == store.index.end()) return res;

    const std::vector<KbEntry>& entries = it->second;
    std::string signature;
    for (const auto& e : entries) {
        const std::string sig = e.answer + "|" + std::string(1, e.type);
        if (signature.empty()) signature = sig;
        else if (sig != signature) { res.ambiguous = true; return res; }
    }

    res.found = true;
    res.score = 1.0;
    res.answer = kbRemapAnswer(entries.front(), userOpts);
    res.explanation = entries.front().explanation;
    res.formatted = kbFormatAnswer(entries.front(), userOpts);
    return res;
}

/// 解析题库文件（UTF-8，支持无 BOM）。格式：题型|题干|选项|答案|解析，# 注释，空行忽略。
inline bool loadKnowledgeBase(const std::string& path) {
    KbStore& store = kbStore();
    store.index.clear();
    store.questionCount = 0;

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)   // fopen 在 MSVC 下被视为不安全，但此处只读本地题库，安全可控
#endif
    FILE* f = std::fopen(path.c_str(), "rb");
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
    if (!f) return false;

    std::string content;
    char buf[4096];
    size_t r = 0;
    while ((r = std::fread(buf, 1, sizeof(buf), f)) > 0) content.append(buf, r);
    std::fclose(f);

    if (content.size() >= 3 &&
        static_cast<unsigned char>(content[0]) == 0xEFu &&
        static_cast<unsigned char>(content[1]) == 0xBBu &&
        static_cast<unsigned char>(content[2]) == 0xBFu) {
        content.erase(0, 3);
    }
    // JSON 数据源：转成行格式后复用下面的解析逻辑（txt 仍完全兼容）。
    if (looksLikeJson(content)) content = jsonToBankLines(content);

    size_t pos = 0;
    while (pos < content.size()) {
        const size_t nl = content.find('\n', pos);
        std::string line = (nl == std::string::npos) ? content.substr(pos) : content.substr(pos, nl - pos);
        pos = (nl == std::string::npos) ? content.size() : nl + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line.front() == '#') continue;

        const std::vector<std::string> fields = kbSplitFields(line, '|');
        if (fields.size() < 4) continue;   // 至少：题型|题干|选项|答案

        KbEntry e;
        e.type = fields[0].empty() ? 0 : fields[0][0];
        e.options = kbSplitFields(fields[2], ';');
        e.options.erase(std::remove(e.options.begin(), e.options.end(), std::string()), e.options.end());
        e.answer = trim(fields[3]);
        e.explanation = fields.size() > 4 ? trim(fields[4]) : std::string();

        const std::vector<std::string> stems = kbSplitSub(fields[1], ";;");
        bool indexed = false;
        for (const std::string& st : stems) {
            const std::string key = kbNormalizeStem(st);
            if (key.empty()) continue;
            store.index[key].push_back(e);
            indexed = true;
        }
        if (indexed) ++store.questionCount;
    }

    store.loadAttempted = true;
    return store.questionCount > 0;
}

// ================================================================ 知识点库（模糊检索）
// 题目库负责精确命中（保证判断题 100% 正确）；知识点库负责概念/简答/开放问法的模糊检索，
// 命中后返回成段详细解析。两者独立索引、互不污染。

struct KbPoint {
    std::string topic;                              // 主题
    std::vector<std::string> aliases;               // 别名 / 常见问法
    std::string category;                           // 分类（教材册次/模块）
    std::string detail;                             // 详细解析正文
    std::vector<std::string> keys;                  // 归一化后的主题+别名，用于匹配
};

struct KbPointStore {
    std::vector<KbPoint> points;
    bool loadAttempted = false;
};

inline KbPointStore& kbPointStore() {
    static KbPointStore s;
    return s;
}

/// 把 UTF-8 字符串切成码点序列（每个元素是一个字符的 UTF-8 字节串）。
inline std::vector<std::string> kbChars(const std::string& s) {
    std::vector<std::string> out;
    const size_t n = s.size();
    size_t k = 0;
    while (k < n) {
        size_t adv = 0;
        kbUtf8Decode(s.data() + k, n - k, adv);
        if (adv == 0) adv = 1;
        out.push_back(s.substr(k, adv));
        k += adv;
    }
    return out;
}

/// 生成字 bigram 集合（中文按相邻两字；长度<2 时退化为单字）。用于 Dice 相似度。
inline std::unordered_map<std::string, int> kBigrams(const std::string& norm) {
    std::unordered_map<std::string, int> m;
    const std::vector<std::string> ch = kbChars(norm);
    if (ch.size() == 1) { m[ch[0]] += 1; return m; }
    for (size_t i = 0; i + 1 < ch.size(); ++i) m[ch[i] + ch[i + 1]] += 1;
    return m;
}

/// Dice 系数：2*|A∩B| / (|A|+|B|)，按重数计算，取值 0~1。
inline double kbDice(const std::unordered_map<std::string, int>& a,
                     const std::unordered_map<std::string, int>& b) {
    size_t inter = 0, sa = 0, sb = 0;
    for (const auto& kv : a) sa += static_cast<size_t>(kv.second);
    for (const auto& kv : b) sb += static_cast<size_t>(kv.second);
    for (const auto& kv : a) {
        auto it = b.find(kv.first);
        if (it != b.end()) inter += static_cast<size_t>(std::min(kv.second, it->second));
    }
    if (sa + sb == 0) return 0.0;
    return 2.0 * static_cast<double>(inter) / static_cast<double>(sa + sb);
}

/// 知识点匹配打分：对主题和每个别名分别算 Dice，再叠加「包含关系」奖励。
/// 返回 0~1 的分数。查询包含完整别名、或别名包含查询，都给强奖励。
inline double kbPointScore(const KbPoint& p, const std::string& qnorm,
                           const std::unordered_map<std::string, int>& qbg) {
    double best = 0.0;
    for (const std::string& key : p.keys) {
        if (key.empty()) continue;
        const double dice = kbDice(qbg, kBigrams(key));
        double s = dice;
        // 包含关系：短词命中尤其有价值（如「法治精神」命中「什么是法治精神」）
        if (!qnorm.empty() && key.find(qnorm) != std::string::npos) s += 0.35;
        if (!key.empty() && qnorm.find(key) != std::string::npos) s += 0.30;
        if (key == qnorm) s += 0.35;
        if (s > best) best = s;
    }
    if (best > 1.0) best = 1.0;
    return best;
}

/// 加载知识点库（UTF-8）。格式：主题|别名(;分隔)|分类|详细解析，# 注释，空行忽略。
inline bool loadKnowledgePoints(const std::string& path) {
    KbPointStore& store = kbPointStore();
    store.points.clear();
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
    FILE* f = std::fopen(path.c_str(), "rb");
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
    if (!f) return false;
    std::string content;
    char buf[4096];
    size_t r = 0;
    while ((r = std::fread(buf, 1, sizeof(buf), f)) > 0) content.append(buf, r);
    std::fclose(f);
    if (content.size() >= 3 && static_cast<unsigned char>(content[0]) == 0xEFu &&
        static_cast<unsigned char>(content[1]) == 0xBBu &&
        static_cast<unsigned char>(content[2]) == 0xBFu) content.erase(0, 3);
    // JSON 数据源：转成行格式后复用下面的解析逻辑（txt 仍完全兼容）。
    if (looksLikeJson(content)) content = jsonToPointLines(content);

    size_t pos = 0;
    while (pos < content.size()) {
        const size_t nl = content.find('\n', pos);
        std::string line = (nl == std::string::npos) ? content.substr(pos) : content.substr(pos, nl - pos);
        pos = (nl == std::string::npos) ? content.size() : nl + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line.front() == '#') continue;
        const std::vector<std::string> fields = kbSplitFields(line, '|');
        if (fields.size() < 4) continue;                 // 主题|别名|分类|解析
        KbPoint p;
        p.topic = trim(fields[0]);
        p.category = trim(fields[2]);
        p.detail = trim(fields[3]);
        if (p.topic.empty() || p.detail.empty()) continue;
        std::vector<std::string> al = kbSplitFields(fields[1], ';');
        for (std::string& a : al) { a = trim(a); if (!a.empty()) p.aliases.push_back(a); }
        p.keys.push_back(p.topic);
        for (const std::string& a : p.aliases) p.keys.push_back(a);
        for (std::string& key : p.keys) key = kbNormalizeCore(key, /*keepAlnum=*/false);
        store.points.push_back(p);
    }
    store.loadAttempted = true;
    return !store.points.empty();
}

/// 模糊检索知识点：返回按分数排序的候选（score 从高到低），仅保留 >= minScore 的。
inline std::vector<std::pair<double, const KbPoint*>> kbSearchPoints(
        const std::string& query, double minScore, size_t topN) {
    std::vector<std::pair<double, const KbPoint*>> out;
    KbPointStore& store = kbPointStore();
    if (store.points.empty()) return out;
    const std::string qnorm = kbNormalizeCore(query, /*keepAlnum=*/false);
    if (qnorm.empty()) return out;
    const auto qbg = kBigrams(qnorm);
    for (const KbPoint& p : store.points) {
        const double score = kbPointScore(p, qnorm, qbg);
        if (score >= minScore) out.push_back({score, &p});
    }
    std::sort(out.begin(), out.end(),
              [](const std::pair<double, const KbPoint*>& x,
                 const std::pair<double, const KbPoint*>& y) { return x.first > y.first; });
    if (out.size() > topN) out.resize(topN);
    return out;
}

/// 格式化知识点命中结果：主题 + 分类 + 成段解析（不是答案字母）。
inline std::string kbFormatPoint(const KbPoint& p, double score) {
    std::string out = DAOFAI_KB_PREFIX "[知识点] ";
    out += p.topic;
    if (!p.category.empty()) out += "（" + p.category + "）";
    out += "\n" + p.detail;
    (void)score;  // 分数用于排序与阈值判断，不展示
    return out;
}

/// 模糊查询知识点：返回相似度最高的一条（带解析），低于阈值则 found=false。
inline KbResult kbLookupPoint(const std::string& question) {
    KbResult res;
    const auto hits = kbSearchPoints(question, DAOFAI_KB_MIN_SCORE, DAOFAI_KB_TOPN);
    if (hits.empty()) return res;
    const KbPoint* p = hits.front().second;
    res.found = true;
    res.isPoint = true;
    res.score = hits.front().first;
    res.topic = p->topic;
    res.category = p->category;
    res.detail = p->detail;
    res.formatted = kbFormatPoint(*p, res.score);
    return res;
}

/// 综合查询：先精确题目（保证小题正确率），未命中再模糊知识点（返回详细解析）。
/// 题目命中时还会用知识点库把解析扩写成【详细解析】（关联主题的成段解析）。
inline KbResult kbLookup(const std::string& question) {
    KbResult exact = kbLookupExact(question);
    if (exact.found && !exact.isPoint) {
        // 解析增强：从知识点库找关联主题，把解析扩写成详细解析
        const auto hits = kbSearchPoints(question, DAOFAI_KB_MIN_SCORE, 1);
        if (!hits.empty()) {
            const KbPoint* p = hits.front().second;
            exact.pointTopic = p->topic;
            exact.pointDetail = p->detail;
            const bool explainOnly = exact.formatted.find("答案：") == std::string::npos;
            if (explainOnly && exact.explanation.empty()) {
                // 解析占位文本直接替换为详细解析
                const std::string ph = "解析：该题暂无解析。";
                const size_t pos = exact.formatted.find(ph);
                if (pos != std::string::npos)
                    exact.formatted.replace(pos, ph.size(), "解析：" + p->detail);
            } else if (exact.explanation.empty()) {
                exact.formatted += "\n解析：" + p->detail;
            } else {
                exact.formatted += "\n详细解析：" + p->detail;
            }
        }
        return exact;
    }
    if (exact.found || exact.ambiguous) return exact;
    return kbLookupPoint(question);
}

/// 首次使用时自动加载题目库 + 知识点库（各试一次，避免反复扫盘）。
inline void kbAutoLoad() {
    // 题目库
    KbStore& qs = kbStore();
    if (!qs.loadAttempted) {
        qs.loadAttempted = true;
        const char* qc[] = {
            DAOFAI_KB_FILE,
            "knowledge/questions/daofa_bank.json",
            "daofa_bank.json",
            "../knowledge/questions/daofa_bank.json",
            "../../knowledge/questions/daofa_bank.json",
            "knowledge/daofa_bank.json",
            "knowledge/questions/daofa_bank.txt",
            "daofa_bank.txt",
            "../knowledge/questions/daofa_bank.txt",
            "../../knowledge/questions/daofa_bank.txt",
            "knowledge/daofa_bank.txt",
            nullptr
        };
        for (const char** c = qc; *c != nullptr; ++c)
            if ((*c)[0] != '\0' && loadKnowledgeBase(*c)) break;
    }
    // 知识点库
    KbPointStore& ps = kbPointStore();
    if (!ps.loadAttempted) {
        ps.loadAttempted = true;
        const char* pc[] = {
            DAOFAI_KB_POINT_FILE,
            "knowledge/points/daofa_points.json",
            "daofa_points.json",
            "../knowledge/points/daofa_points.json",
            "../../knowledge/points/daofa_points.json",
            "knowledge/daofa_points.json",
            "knowledge/points/daofa_points.txt",
            "daofa_points.txt",
            "../knowledge/points/daofa_points.txt",
            "../../knowledge/points/daofa_points.txt",
            "knowledge/daofa_points.txt",
            nullptr
        };
        for (const char** c = pc; *c != nullptr; ++c)
            if ((*c)[0] != '\0' && loadKnowledgePoints(*c)) break;
    }
}

// ------------------------------------------------------- 用户喜好（本地学习）
// 只记录「问过什么 / 命中了哪个知识点 / 多少次 / 最近什么时候」，不联网、不上传。
struct KbPrefItem {
    std::string key;         // 归一化后的检索键
    std::string query;       // 用户原始问法（截断保存）
    std::string topic;       // 命中的知识点主题（可选）
    std::string category;    // 命中的知识点分类（可选）
    int count = 1;
    long long last = 0;      // Unix 秒
};

inline std::vector<KbPrefItem>& kbPrefs() {
    static std::vector<KbPrefItem> data;
    return data;
}

inline long long kbUnixSeconds() {
    return static_cast<long long>(std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}

inline void kbRecordInterest(const std::string& query,
                             const std::string& topic = std::string(),
                             const std::string& category = std::string()) {
    const std::string q = trim(query);
    if (q.empty()) return;
    const std::string norm = kbNormalizeCore(q, /*keepAlnum=*/false);
    const std::string key = norm.empty() ? q : norm;
    std::vector<KbPrefItem>& prefs = kbPrefs();
    for (KbPrefItem& it : prefs) {
        if (it.key != key) continue;
        it.query = q.substr(0, 100);
        it.count += 1;
        it.last = kbUnixSeconds();
        if (!topic.empty()) { it.topic = topic; it.category = category; }
        return;
    }
    KbPrefItem item;
    item.key = key;
    item.query = q.substr(0, 100);
    item.topic = topic;
    item.category = category;
    item.count = 1;
    item.last = kbUnixSeconds();
    prefs.push_back(item);
}

inline void kbRecordInterest(const std::string& query, const KbResult& result) {
    if (!result.found) return;
    kbRecordInterest(query,
                     result.isPoint ? result.topic : std::string(),
                     result.isPoint ? result.category : std::string());
}

/// 只补充命中的知识点主题，不再增加次数（askAI 已在入口记录过一次提问）。
inline void kbMarkInterestTopic(const std::string& query, const std::string& topic,
                                const std::string& category) {
    if (topic.empty()) return;
    const std::string q = trim(query);
    const std::string norm = kbNormalizeCore(q, /*keepAlnum=*/false);
    const std::string key = norm.empty() ? q : norm;
    for (KbPrefItem& it : kbPrefs()) {
        if (it.key == key) { it.topic = topic; it.category = category; return; }
    }
}

// ------------------------------------------------------- 回答意图：题目 vs 解析
inline bool kbContains(const std::string& s, const char* word) {
    return s.find(word) != std::string::npos;
}
inline void kbEraseAll(std::string& s, const char* word) {
    const std::string w(word);
    if (w.empty()) return;
    size_t pos = 0;
    while ((pos = s.find(w, pos)) != std::string::npos) s.erase(pos, w.size());
}

/// 用户明确要求「解析/讲解/解释」时，只给解析，不给题干和答案。
inline bool kbWantsParseOnly(const std::string& q) {
    static const char* keys[] = {
        "解析", "讲解", "解释", "分析一下", "详细说明", "只给解析", "只要解析", "不要答案"
    };
    for (const char* k : keys) if (kbContains(q, k)) return true;
    return false;
}

/// 去掉意图词，用剩下的内容去查库（「解析：我国的根本政治制度是____」仍能精确命中）。
inline std::string kbStripParseIntent(std::string q) {
    static const char* words[] = {
        "请", "帮我", "麻烦", "一下", "这道题", "这道", "题目",
        "的解析", "解析", "讲解", "解释", "详细说明", "只给", "只要", "不要答案", "：", ":"
    };
    for (const char* w : words) kbEraseAll(q, w);
    return trim(q);
}

/// 用户给的是一道题（含疑问词/问号/填空/选项）时，先给答案再给解析。
inline bool kbLooksLikeQuestion(const std::string& q) {
    if (q.find('?') != std::string::npos || q.find(std::string("\xEF\xBC\x9F")) != std::string::npos) return true;
    if (q.find("____") != std::string::npos) return true;
    static const char* marks[] = {
        "什么", "为什么", "为啥", "怎么", "怎样", "如何", "哪些", "多少",
        "是否", "对吗", "错吗", "是不是", "吗", "呢", "包括", "不包括", "不属于", "谈谈", "理解"
    };
    for (const char* m : marks) if (kbContains(q, m)) return true;
    return false;
}

inline std::string kbShortAnswer(const KbResult& r) {
    if (!r.isPoint) return r.answer;
    if (!r.topic.empty() && r.topic.size() <= 24) return r.topic;
    const size_t stop = r.detail.find_first_of("。；;\n");
    const std::string first = (stop == std::string::npos) ? r.detail : r.detail.substr(0, stop);
    return first.size() <= 24 ? first : first.substr(0, 24);
}

/// 统一渲染：题目=答案在前解析在后；解析请求=只给解析；开放题=答案要点+解析。
inline std::string kbFormatByIntent(const std::string& originalQuery, const KbResult& r) {
    if (!r.found) return r.formatted;
    if (kbWantsParseOnly(originalQuery)) {
        std::string body;
        if (r.isPoint) {
            body = r.detail;
        } else {
            body = r.explanation;
            if (!r.pointDetail.empty())
                body += body.empty() ? r.pointDetail : ("\n详细解析：" + r.pointDetail);
        }
        return std::string(DAOFAI_KB_PREFIX) + "解析：" +
               (body.empty() ? std::string("该题暂无解析。") : body);
    }
    if (!r.isPoint) return r.formatted;   // 题目标准答案已经在最前面
    if (kbLooksLikeQuestion(originalQuery)) {
        std::string out = std::string(DAOFAI_KB_PREFIX) + "答案：" + kbShortAnswer(r);
        if (!r.detail.empty()) out += "\n解析：" + r.detail;
        return out;
    }
    return r.formatted;                   // 单纯概念：主题 + 解析，不给答案
}

}  // namespace detail

// ------------------------------------------------------------------ 对外接口

/// 判断返回值是不是错误说明（前向声明，供 askAI 使用）
inline bool isError(const std::string& result);

/// 向本地 Ollama 提问，同步返回模型回答。
///
/// 仅在 DAOFAI_KB_ONLY=0（启用 Ollama）时可用；纯知识库模式下给出一个说明性错误，
/// 不会真的去连 Ollama（也无需链接 libcurl）。
#if DAOFAI_KB_ONLY
inline std::string askOlammaAI(std::string) {
    return DAOFAI_ERROR_PREFIX "本编译已关闭 Ollama（DAOFAI_KB_ONLY=1），只走知识库，不调用模型。";
}
#else
inline std::string askOlammaAI(std::string p) {
    const std::string question = detail::trim(std::move(p));
    if (question.empty()) return DAOFAI_ERROR_PREFIX "问题不能为空。";

    std::string error;
    if (!detail::ensureService(error)) return error;

    const std::string model = DAOFAI_MODEL;
    const std::string payload = detail::chatPayload(model, question);

    const detail::ChatOutcome first = detail::chatOnce(payload);
    if (first.done) return first.text;

    if (first.modelMissing) {
#if DAOFAI_AUTOPULL
        // Ollama 自己把模型拉下来就行了，拉到再问一次
        std::string pullError;
        if (detail::pullModel(model, pullError)) {
            const detail::ChatOutcome retry = detail::chatOnce(payload);
            return retry.done ? retry.text : (DAOFAI_ERROR_PREFIX "调用 Ollama 失败：" + retry.text);
        }
        return DAOFAI_ERROR_PREFIX "拉取模型 " + model + " 失败：" + pullError;
#else
        return detail::missingModelMessage(model);
#endif
    }

    return DAOFAI_ERROR_PREFIX "调用 Ollama 失败：" + first.text;
}
#endif

/// 向 OpenAI 兼容平台（默认智谱 glm-4.7-flash 免费模型，也可换 Z.ai / 魔搭等）提问。
///
/// 只要编译时 -DDAOFAI_OPENAI_API_KEY="\"sk-...\"" 填了 Key（配合 DAOFAI_KB_ONLY=0 启用
/// 网络路径），即可通过 /chat/completions 调用在线大模型——只需 API Key、无需本地部署。
/// 默认平台免费且 API 不强制实名；魔搭 ModelScope 需阿里云实名，失败时会说人话并建议换平台。
/// 未配置时返回说明性错误。
#if DAOFAI_KB_ONLY
inline std::string askOpenAI(std::string) {
    return DAOFAI_ERROR_PREFIX "本编译为纯知识库模式（DAOFAI_KB_ONLY=1），未启用 OpenAI 兼容接口。"
           "请以 -DDAOFAI_KB_ONLY=0 -DDAOFAI_OPENAI_API_KEY=\\\"你的Key\\\" 重新编译。";
}
#else
inline std::string askOpenAI(std::string p) {
    const std::string question = detail::trim(std::move(p));
    if (question.empty()) return DAOFAI_ERROR_PREFIX "问题不能为空。";
    if (!detail::openaiEnabled())
        return DAOFAI_ERROR_PREFIX "未配置 OpenAI 兼容接口：编译时请定义 DAOFAI_OPENAI_API_KEY（"
               "如智谱 BigModel / Z.ai / 魔搭等平台的 API Key）。";
    const detail::ChatOutcome r = detail::openaiOnce(detail::openaiPayload(question));
    return r.done ? r.text : (DAOFAI_ERROR_PREFIX "调用 OpenAI 兼容接口失败：" + r.text);
}
#endif

/// askAI：向知识库提问（默认纯知识库模式）。
///
/// 默认【纯知识库模式】(DAOFAI_KB_ONLY=1)：先精确查题库存「小题/选择题/判断题」的标准答案
/// （保证正确率、判断题 100% 对）；未命中再用模糊检索查知识点库，返回成段详细解析。
/// 全程不上模型、不依赖 Ollama、不需要 libcurl；两者都不命中才明确返回「未收录」。
///
/// 关闭纯知识库模式（DAOFAI_KB_ONLY=0）：启用 Ollama/curl 路径，行为为「知识库优先」
/// ——命中即返回；未命中再走 Ollama；模型又不可用才报错。
inline std::string askAI(std::string p) {
    const std::string question = detail::trim(std::move(p));
    if (question.empty()) return DAOFAI_ERROR_PREFIX "问题不能为空。";
    detail::kbRecordInterest(question);   // 用户喜好：只存本机内存，记录问过什么
    const bool parseOnly = detail::kbWantsParseOnly(question);
    std::string lookupQ = parseOnly ? detail::kbStripParseIntent(question) : question;
    if (lookupQ.empty()) lookupQ = question;

#if DAOFAI_KB_ONLY
    detail::kbAutoLoad();
    const bool anyLoaded = detail::kbStore().questionCount > 0 || !detail::kbPointStore().points.empty();
    if (anyLoaded) {
        const detail::KbResult kb = detail::kbLookup(lookupQ);
        if (kb.found) {
            detail::kbMarkInterestTopic(lookupQ, kb.isPoint ? kb.topic : std::string(),
                                        kb.isPoint ? kb.category : std::string());
            return detail::kbFormatByIntent(question, kb);  // 题目先答案后解析；解析请求只给解析
        }
        if (kb.ambiguous) return DAOFAI_ERROR_PREFIX "该题干存在多个不同答案，知识库无法唯一确定，请更具体地描述题目。";
        return DAOFAI_ERROR_PREFIX "知识库未收录该问题，也没有匹配的知识点。可补充题库/知识点库后加载。";
    }
    return DAOFAI_ERROR_PREFIX "知识库未加载（未找到题库/知识点库文件）。可用 loadKnowledgeBase/loadKnowledgePoints 显式加载。";
#else
#if DAOFAI_KB_FIRST
    detail::kbAutoLoad();
    const bool anyLoaded = detail::kbStore().questionCount > 0 || !detail::kbPointStore().points.empty();
    if (anyLoaded) {
        const detail::KbResult kb = detail::kbLookup(lookupQ);
        if (kb.found) {
            detail::kbMarkInterestTopic(lookupQ, kb.isPoint ? kb.topic : std::string(),
                                        kb.isPoint ? kb.category : std::string());
            return detail::kbFormatByIntent(question, kb);
        }
    }
#endif

    // OpenAI 兼容接口（填了 API Key 才启用）：知识库未命中时优先走在线大模型
    if (detail::openaiEnabled()) {
        const detail::ChatOutcome oa = detail::openaiOnce(detail::openaiPayload(question));
        if (oa.done) return oa.text;
    }

    const std::string modelResult = askOlammaAI(question);
    if (!isError(modelResult)) return modelResult;

#if DAOFAI_KB_FIRST
    if (detail::kbStore().questionCount > 0 || !detail::kbPointStore().points.empty()) {
        const std::string reason = modelResult.substr(std::string(DAOFAI_ERROR_PREFIX).size());
        return DAOFAI_ERROR_PREFIX "知识库未收录该问题，且模型暂不可用（" + reason + "）。"
               "可补充题库，或检查 OpenAI/Ollama 配置后再试。";
    }
#endif
    return modelResult;
#endif
}

/// 判断返回值是不是错误说明
inline bool isError(const std::string& result) {
    return detail::startsWith(result, DAOFAI_ERROR_PREFIX);
}

// ------------------------------------------------------------------ 知识库接口

/// 综合查询：先精确查题目库（小题/选择/判断，答案 100% 正确），未命中再模糊查知识点库
/// （返回成段详细解析）。结果 formatted 以 DAOFAI_KB_PREFIX 开头，可用 isKnowledgeBaseAnswer 判别。
inline detail::KbResult kbLookup(const std::string& question) {
    detail::kbAutoLoad();
    return detail::kbLookup(question);
}

/// 模糊检索知识点，返回按相似度排序的候选（每项：分数 + 主题 + 分类 + 详细解析）。
/// 供 UI 展示多条候选使用；askAI/askKnowledgeBase 默认采用第一名。
struct KbSearchHit {
    double score;
    std::string topic;
    std::string category;
    std::string detail;
};
inline std::vector<KbSearchHit> kbSearch(const std::string& query, size_t topN = DAOFAI_KB_TOPN) {
    detail::kbAutoLoad();
    std::vector<KbSearchHit> out;
    const auto hits = detail::kbSearchPoints(query, DAOFAI_KB_MIN_SCORE, topN);
    for (const auto& h : hits) {
        out.push_back({h.first, h.second->topic, h.second->category, h.second->detail});
    }
    detail::kbRecordInterest(query);
    if (!out.empty()) detail::kbMarkInterestTopic(query, out[0].topic, out[0].category);
    return out;
}

/// 问知识库：题目命中返回标准答案；概念/开放问法命中返回详细解析；
/// 未收录 / 歧义返回以 DAOFAI_ERROR_PREFIX 开头的说明。
inline std::string askKnowledgeBase(const std::string& question) {
    detail::kbAutoLoad();
    detail::kbRecordInterest(question);
    const bool parseOnly = detail::kbWantsParseOnly(question);
    std::string lookupQ = parseOnly ? detail::kbStripParseIntent(question) : question;
    if (lookupQ.empty()) lookupQ = question;
    const detail::KbResult r = detail::kbLookup(lookupQ);
    if (r.found) {
        detail::kbMarkInterestTopic(lookupQ, r.isPoint ? r.topic : std::string(),
                                    r.isPoint ? r.category : std::string());
        return detail::kbFormatByIntent(question, r);
    }
    if (r.ambiguous) return DAOFAI_ERROR_PREFIX "该题干存在多个不同答案，知识库无法唯一确定，请更具体地描述题目。";
    return DAOFAI_ERROR_PREFIX "知识库未收录该问题，也没有匹配的知识点。";
}

/// 显式加载题库文件（UTF-8）。成功返回 true；失败（文件不存在 / 格式为空）返回 false。
inline bool loadKnowledgeBase(const std::string& path) {
    return detail::loadKnowledgeBase(path);
}

/// 显式加载知识点库文件（UTF-8）。格式：主题|别名(;分隔)|分类|详细解析。
inline bool loadKnowledgePoints(const std::string& path) {
    return detail::loadKnowledgePoints(path);
}

/// 已收录题目数量（含同义题干算一题）。
inline size_t kbSize() {
    return detail::kbStore().questionCount;
}

/// 已收录知识点数量。
inline size_t kbPointCount() {
    return detail::kbPointStore().points.size();
}

/// 判断一段文本是不是来自知识库（命中题目标准答案或知识点解析时前缀相同）。
inline bool isKnowledgeBaseAnswer(const std::string& text) {
    return detail::startsWith(text, DAOFAI_KB_PREFIX);
}

// ---------------------------------------------------------------- 用户喜好接口
// 纯本地：记录问过什么、命中过哪个知识点、频次与最近时间；可用于 UI 的「猜你想搜」。
struct KbPreference {
    std::string query;      // 用户原始问法
    std::string topic;      // 命中的知识点主题（题目命中时为空）
    std::string category;   // 命中的知识点分类
    int count;              // 提问次数
    long long last;         // 最近提问时间（Unix 秒）
};

/// 保存到 TSV 文件（UTF-8）。返回 false 表示文件不可写。
inline bool saveKbPreferences(const std::string& path) {
    std::ofstream out(path.c_str(), std::ios::binary);
    if (!out) return false;
    for (const detail::KbPrefItem& it : detail::kbPrefs()) {
        out << it.key << '\t' << it.query << '\t' << it.topic << '\t' << it.category
            << '\t' << it.count << '\t' << it.last << '\n';
    }
    return out.good();
}

/// 从 TSV 文件读入并合并（同名键累加次数）。返回 false 表示文件不存在。
inline bool loadKbPreferences(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) return false;
    std::vector<detail::KbPrefItem>& prefs = detail::kbPrefs();
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f;
        size_t pos = 0;
        for (int i = 0; i < 6; ++i) {
            const size_t tab = line.find('\t', pos);
            if (tab == std::string::npos) { f.push_back(line.substr(pos)); pos = line.size(); }
            else { f.push_back(line.substr(pos, tab - pos)); pos = tab + 1; }
        }
        if (f.size() < 6 || f[0].empty()) continue;
        detail::KbPrefItem it;
        it.key = f[0];
        it.query = f[1];
        it.topic = f[2];
        it.category = f[3];
        it.count = std::atoi(f[4].c_str());
        if (it.count <= 0) it.count = 1;
        it.last = static_cast<long long>(std::atoll(f[5].c_str()));
        bool merged = false;
        for (detail::KbPrefItem& old : prefs) {
            if (old.key != it.key) continue;
            old.count += it.count;
            if (it.last > old.last) {
                old.last = it.last; old.topic = it.topic;
                old.category = it.category; old.query = it.query;
            }
            merged = true;
            break;
        }
        if (!merged) prefs.push_back(it);
    }
    return true;
}

/// 编译期指定 DAOFAI_PREF_FILE 时，首次使用偏好自动读取一次。
inline void kbEnsurePreferencesLoaded() {
    static bool tried = false;
    if (tried) return;
    tried = true;
    if (DAOFAI_PREF_FILE[0] != '\0') loadKbPreferences(DAOFAI_PREF_FILE);
}

/// 手动记录一条兴趣（askAI/askKnowledgeBase/kbSearch 命中时已自动记录）。
inline void recordKbInterest(const std::string& query,
                             const std::string& topic = std::string(),
                             const std::string& category = std::string()) {
    kbEnsurePreferencesLoaded();
    detail::kbRecordInterest(query, topic, category);
}

/// 读取全部偏好（按最近时间倒序）。
inline std::vector<KbPreference> kbPreferences() {
    kbEnsurePreferencesLoaded();
    std::vector<KbPreference> out;
    const std::vector<detail::KbPrefItem>& src = detail::kbPrefs();
    out.reserve(src.size());
    for (const detail::KbPrefItem& it : src) {
        out.push_back({it.query, it.topic, it.category, it.count, it.last});
    }
    std::sort(out.begin(), out.end(), [](const KbPreference& a, const KbPreference& b) {
        return a.last > b.last;
    });
    return out;
}

inline size_t kbPreferenceCount() { return kbPreferences().size(); }

inline void clearKbPreferences() { detail::kbPrefs().clear(); }

/// 推荐问法：直接取自知识点库主题（不是用户的历史记录），用于「猜你想搜：XX」。
/// 知识点库未加载时用内置常用例题兜底。UI 可直接填进输入框 placeholder。
inline std::vector<std::string> kbSuggestQueries(size_t n = 3) {
    if (n == 0) return std::vector<std::string>();
    detail::kbAutoLoad();
    std::vector<std::string> out;
    for (const detail::KbPoint& p : detail::kbPointStore().points) {
        if (p.topic.empty() || p.topic.size() > 24) continue;
        if (std::find(out.begin(), out.end(), p.topic) != out.end()) continue;
        out.push_back(p.topic);
        if (out.size() >= n) return out;
    }
    static const char* hot[] = {
        "我国的根本政治制度是____", "法治精神", "为什么说改革开放是强国之路",
        "公民的基本义务", "人民代表大会制度", "民族团结", "全面依法治国"
    };
    for (const char* q : hot) {
        const std::string text(q);
        if (std::find(out.begin(), out.end(), text) != out.end()) continue;
        out.push_back(text);
        if (out.size() >= n) break;
    }
    return out;
}

/// 第一条推荐问法（无历史时给常用例题），用于「猜你想搜：XX」。
inline std::string kbSuggestQuery() {
    const std::vector<std::string> v = kbSuggestQueries(1);
    return v.empty() ? std::string() : v[0];
}

}  // namespace daofa
