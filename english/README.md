# 英语智能体（全学段离线知识库 + 网页版）

与「道法智能体」同一套零依赖引擎（`include/daofa_ai.h`），数据完全独立。纯离线可用，默认不联网、不需要 API Key、不需要 Ollama 或 libcurl；也可在网页里填 OpenAI 兼容 API Key 作为未命中时的在线兜底。

## 数据规模

- **题库 332 题**：252 单选 / 16 多选 / 16 判断 / 25 填空 / 23 简答，平均解析 131 字，作业帮式「考点 + 分析 + 结论」
- **知识点 409 条**：平均详解 280 字，支持中文提问与 bigram/Dice 模糊检索
- **四学段全覆盖，无断层**：

| 学段 | 知识点 | 覆盖模块 |
|---|---|---|
| 小学（1–6 年级） | 102 | 26 字母与书写、音素音标与自然拼读、开闭音节与字母组合、主题词汇（数字/颜色/家庭/食物/天气/时间/职业/方位等）、be 动词/人称与物主代词/名词复数/一般现在时/现在进行时/一般过去时/一般将来时/There be/can/介词/祈使句、问候购物问路电话等交际句型、看图写词与连词成句等题型方法 |
| 初中（7–9 年级） | 130 | 48 国际音标与连读失去爆破语调、名词所有格/反身与不定代词/数词/比较级最高级/介词连词/八大时态/被动语态/系动词助动词情态动词/非谓语/主谓一致/短语动词、五大句型/疑问反意感叹句/宾语从句/直接间接引语/四类状语从句/定语从句、spend-cost-take-pay 等 20 组词义辨析、构词法、中考全题型与写作 |
| 高中（必修 1–3 + 选择性必修 1–4） | 92 | 完成进行时/时态呼应/进阶被动、非谓语全形态（不定式/动名词/分词/独立主格/with 复合结构）、名词性从句与三大从句深化、虚拟语气全类型、倒装强调省略、主谓一致进阶、比较与否定、长难句拆解、3500 词与熟词生义/词根词缀/写作词汇升级、语法填空/七选五/完形/阅读/应用文/读后续写、英美概况节日文学与跨文化 |
| 大学（大学英语 / 四六级 / 考研 / 英语专业） | 85 | 层级句法与悬垂修饰语、名词化与语篇衔接、学术读写（IMRaD/thesis/hedging/APA/批判性阅读/摘要/presentation）、英汉翻译（直译意译/增译减译/长句拆分/文化缺省）、四级 4500 至专八 13000 词与拉丁希腊词根、语言学九分支（语音/音系/形态/句法/语义/语用/社会/二语习得/语料库）、英美文学史与文学术语、翻译理论（信达雅/功能对等/目的论/归化异化）、Hall/Hofstede/面子理论/后殖民、CET/考研/雅思托福/专四专八专项 |

## 文件结构

```
english/
├── index.html                         ← 英语智能体网页（内嵌全部 JSON 与行格式数据，双击即用）
├── english-ai.zip                     ← 分发包
├── README.md
├── knowledge/
│   ├── questions/english_bank.json    ← 题库权威数据源（332 题）
│   ├── questions/english_bank.txt     ← 兼容快照（与 JSON 数据行等价）
│   ├── points/english_points.json     ← 知识点权威数据源（409 条）
│   └── points/english_points.txt      ← 兼容快照
└── build/
    ├── data_primary.py / data_junior.py / data_senior.py / data_college.py
    ├── data_senior_q.py / data_college_q.py / data_extra.py
    ├── build_all.py                   ← 合并 + 校验 + 生成 JSON/txt
    ├── build_web.py                   ← 基于 web/index.html 生成英语网页
    ├── fix_questions.py               ← 题目唯一答案修正记录
    ├── check_all.js                   ← JSON/txt/网页全链路校验（19 项）
    └── test_english.cpp               ← C++ 引擎回归（14 项 + 16 判断题全量）
```

## 使用

1. **网页版**：直接打开 `english/index.html`。支持离线精确问答、知识点模糊解析、刷题练习（按题型筛选与判分）、收藏/错题本、统计、深浅主题、Markdown 渲染、消息复制/朗读/收藏、`Ctrl+K` 聚焦提问框；所有偏好与进度只存浏览器本机。
2. **C++ 接入**：复用 `include/daofa_ai.h`，指定加载英语库即可：

```cpp
#include "daofa_ai.h"
#include <iostream>
int main() {
    daofa::loadKnowledgeBase("english/knowledge/questions/english_bank.json");
    daofa::loadKnowledgePoints("english/knowledge/points/english_points.json");
    std::cout << daofa::askAI("如何理解虚拟语气？") << '\n';
}
```
编译：`cl /std:c++17 /EHsc /DDAOFAI_USE_CURL_HEADERS=0 /I include app.cpp`（默认纯知识库，无需 libcurl）。

## 输出规则（与道法智能体一致）

- 贴出题干 + A/B/C/D 选项 → 先给答案，再给详细解析
- 下划线 / 无选项 → 只给解析，不标「单选题」、不给 ABCD
- 判断题 → 给「对 / 错」+ 详细解析
- 只要求「解析」→ 只给解析，不给题干与答案
- 「猜你想搜」来自学习阶段与提问兴趣，不是历史记录

## 校验与回归

```bash
python english/build/build_all.py     # 重建 JSON/txt + 结构校验
python english/build/build_web.py     # 重建 english/index.html
node english/build/check_all.js       # 19/19 通过
# C++：cl /std:c++17 /W4 /utf-8 /EHsc /DDAOFAI_USE_CURL_HEADERS=0 /I include english/build/test_english.cpp
#      在项目根目录运行 exe：14 项全过，16 判断题全对
```

> 引擎归一化已兼容英文题干：含英文字母时保留字母数字并忽略大小写；纯中文题干仍沿用原逻辑，道法项目 44 项 C++ 测试与 23/23 网页测试全部通过。
