# 知识库目录

道法智能体的知识数据以**结构化 JSON 为权威数据源**，同时保留等价的纯文本 UTF-8 版本兼容旧工具；无任何外部依赖，C++ 库与网页版共用同一份。

## 现行数据文件

### JSON（权威数据源，推荐编辑）

- `questions/daofa_bank.json` —— **题目库**（544 题：368 单选 / 16 多选 / 107 判断 / 10 填空 / 43 简答）
  - 覆盖：初中统编版七～九年级逐框 + 小学道德与法治 + 高中思想政治（必修+选必）+ 大学思政课
  - 结构：`{meta, questions:[{type, typeName, stem, aliases[], options[], answer, explanation}]}`
    - `aliases` 为同义题干（对应旧 txt 的 `题干;;题干2`）；`options` 为选项数组
  - 用途：**精确命中**，给标准答案；判断题只走这里，保证 100% 正确
- `points/daofa_points.json` —— **知识点库**（377 条：初中七～九年级 152 条逐框覆盖 + 小学 59 条 + 高中 92 条（必修+选修）+ 大学 74 条）
  - 结构：`{meta, points:[{topic, aliases[], category, detail}]}`
  - 用途：**模糊检索**（UTF-8 bigram Dice + 别名加权），命中返回成段详细解析

### 纯文本（兼容保留，与 JSON 完全等价）

- `questions/daofa_bank.txt` —— 格式 `题型|题干[;;同义题干]|选项(;分隔)|答案|解析`
- `points/daofa_points.txt` —— 格式 `主题|别名(;分隔)|分类|详细解析`
- 两者均以 `#` 注释、空行忽略。C++ 与网页的加载器会**自动识别**内容是 JSON 还是 txt。

## 编辑与同步流程

1. 编辑 JSON（推荐）或 txt 之一。
2. 若改了 JSON，重新生成 txt 保持同步：
   - `node build/json_to_txt.js`（JSON → txt，保留原 `#` 注释位置）
   - 或反向：`node build/txt_to_json.js`（txt → JSON）
3. 校验：`node build/check_bank.js`、`node build/check_points.js`、数据行一致性 `node build/check_roundtrip.js`。
   可选：新增题目后可运行 `node build/add_aliases.js` 自动补同义问法别名（如「…是____」→ 去掉「是」的短问法），只添加与已有键无冲突的别名，保证不改变答案。
4. 注入网页：`node build/inject_kb.js` —— 优先从 JSON 读取，把库内嵌进 `web/index.html`
   的 `KB_RAW` / `KB_POINTS_RAW`（行格式）与 `KB_BANK_JSON` / `KB_POINTS_JSON`（JSON 原文）。
5. 网页「知识库」页提供「↓ 题库 JSON / ↓ 知识点 JSON」下载按钮，导出当前内嵌 JSON。

C++ 加载顺序：自动加载时**优先找 `.json`，找不到再回退 `.txt`**；`loadKnowledgeBase()` / `loadKnowledgePoints()` 也按内容自动识别两种格式。

## 目录占位说明

- `textbooks/`、`outlines/`：预留目录，可放教材/提纲原始资料供人工整理成上面两种格式。
  当前实现不读取它们，也不需要 embedding / 向量数据库。
