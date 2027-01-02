# -*- coding: utf-8 -*-
"""合并英语四学段数据 -> JSON 权威数据源 + txt 兼容快照，并做完整性校验。"""
import io, json, os, re, sys
from collections import Counter

BASE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(BASE)
sys.path.insert(0, BASE)

import data_primary, data_junior, data_senior, data_college, data_senior_q, data_college_q, data_extra

TYPE_NAME = {"C": "单选题", "M": "多选题", "J": "判断题", "F": "填空题", "S": "简答题"}

# 中文提问 -> 英文术语主题 的检索别名补充
EXTRA_POINT_ALIASES = {
    "语音学 phonetics": ["发音部位", "发音方式", "元音分类"],
    "音系学 phonology": ["音位", "最小对立对", "音位变体", "音系规则"],
    "形态学 morphology": ["词素", "自由词素", "黏着词素", "词根词缀"],
    "句法学 syntax": ["短语结构", "中心词", "依存语法"],
    "语义学 semantics": ["涵义", "指称", "上下义关系", "语义场"],
    "语用学 pragmatics": ["会话含义", "语境", "合作原则", "礼貌原则"],
    "言语行为理论三分": ["言内行为", "言外行为", "言后行为", "言语行为"],
    "预设与蕴涵": ["预设", "蕴涵", "语义预设"],
    "语义场与语义特征": ["语义场", "义素分析", "语义特征"],
    "二语习得 SLA": ["中介语", "石化", "输入假说", "二语习得"],
    "社会语言学": ["语域", "方言", "语码转换"],
    "历史语言学与语言演变": ["元音大推移", "古英语", "语法化"],
    "语言类型学": ["孤立语", "黏着语", "屈折语", "基本语序"],
    "普遍语法与乔姆斯基": ["普遍语法", "语言习得机制", "乔姆斯基"],
    "语料库语言学": ["语料库", "搭配", "语义韵", "索引行"],
    "翻译单位与对等层次": ["翻译单位", "功能对等", "形式对等"],
    "中国翻译传统": ["信达雅", "严复", "傅雷", "化境"],
    "西方翻译理论": ["功能对等", "目的论", "归化异化", "奈达"],
    "Hall 高低语境文化": ["高低语境", "高语境", "低语境", "霍尔"],
    "Hofstede 文化维度": ["权力距离", "文化维度", "个人主义"],
    "面子理论与礼貌策略": ["面子理论", "礼貌策略", "面子威胁行为"],
    "后殖民与东方主义": ["东方主义", "萨义德", "后殖民"],
    "英汉语言差异": ["形合", "意合", "形合与意合", "话题突出"],
    "应用翻译类型": ["公示语翻译", "商务翻译", "科技翻译", "法律翻译"],
    "世界英语与英语变体": ["世界英语", "英语变体", "内圈外圈"],
    "翻译技术与语料库辅助翻译": ["翻译记忆", "机器翻译", "CAT"],
    "英国文学分期": ["英国文学史", "古英语文学", "中古英语"],
    "文艺复兴与莎士比亚": ["莎士比亚", "哈姆雷特", "十四行诗", "人文主义"],
    "英国浪漫主义": ["浪漫主义", "华兹华斯", "济慈", "雪莱"],
    "维多利亚文学与现代主义": ["意识流", "现代主义", "狄更斯", "伍尔夫"],
    "美国文学：超验主义到现代主义": ["超验主义", "爱默生", "惠特曼", "海明威"],
    "战后美国文学与少数族裔": ["托妮·莫里森", "垮掉的一代", "后现代主义"],
    "文学术语与批评视角": ["伏笔", "象征", "反讽", "意识流"],
    "诗歌要素与格律": ["十四行诗", "格律", "自由诗", "意象派"],
    "学术阅读策略": ["略读", "查读", "精读", "skimming"],
    "批判性阅读": ["相关不等于因果", "隐含假设", "论证评估"],
    "学术写作结构与 IM RaD": ["IMRaD", "论文结构", "引言方法结果讨论"],
    "引文、转述与避免抄袭": ["APA", "MLA", "转述", "抄袭"],
    "学术语体与谨慎表达": ["hedging", "缓和表达", "谨慎表达"],
    "英汉翻译：直译与意译": ["直译", "意译"],
    "英汉翻译：增译与减译": ["增译", "减译", "词类转换"],
    "英汉翻译：长句拆分与语序": ["长句拆分", "语序调整", "被动语态转换"],
    "文化缺省与翻译补偿": ["文化缺省", "音译", "注释"],
    "长难句与层级句法": ["长难句", "句子主干", "嵌套从句"],
    "非限定性分句与悬垂修饰语": ["悬垂修饰语", "非限定分句"],
    "省略与替代": ["do so", "省略", "替代"],
    "名词化与正式文体": ["名词化", "学术文体"],
    "强调与焦点结构": ["强调句", "焦点结构", "分裂句"],
    "让步倒装与比较倒装": ["让步倒装", "部分倒装"],
    "情态动词的认识与义务模态": ["认识情态", "义务情态", "情态动词推测"],
    "语篇衔接与连贯": ["衔接", "连贯", "cohesion"],
    "常见病句与文体修订": ["逗号拼接", "病句", "悬垂修饰"],
}

def norm_stem(s):
    out = []
    for ch in s:
        cp = ord(ch)
        if cp <= 32 or 33 <= cp <= 47 or 58 <= cp <= 64 or 91 <= cp <= 96 or 123 <= cp <= 126 or 0x3000 <= cp <= 0x303f or 0xff00 <= cp <= 0xffef:
            continue
        out.append(ch.lower() if "A" <= ch <= "Z" else ch)
    return "".join(out)

points_raw = (data_primary.POINTS + data_junior.POINTS + data_senior.POINTS
              + data_college.POINTS + data_extra.POINTS)
questions_raw = (data_primary.QUESTIONS + data_junior.QUESTIONS
                 + data_senior_q.QUESTIONS + data_college_q.QUESTIONS
                 + data_extra.QUESTIONS)

errors = []
points = []
seen_topic = {}
for cat, topic, aliases, detail in points_raw:
    if topic in seen_topic:
        errors.append("知识点主题重复: " + topic)
        continue
    seen_topic[topic] = True
    al = [a.strip() for a in aliases.split(";") if a.strip()] if aliases else []
    for field in (cat, topic, detail):
        if "|" in field:
            errors.append("知识点字段含竖线: " + topic)
    if len(detail) < 40:
        errors.append("知识点解析过短: " + topic)
    # 为带英文的术语类主题补中文检索别名，方便用中文提问命中
    for cn in EXTRA_POINT_ALIASES.get(topic, []):
        if cn not in al:
            al.append(cn)
    points.append({"topic": topic, "aliases": al, "category": cat, "detail": detail})

# 源数据里的 aliases 是考点标签而非同义题干，不作为精确命中键；
# 统一按题干自动生成无冲突的「短问法」别名（与道法项目同源规则）。
def short_alias(stem):
    s = norm_stem(stem)
    for w in ("____", "什么", "怎么", "怎样", "如何", "为何", "为什么", "为啥", "哪些", "多少", "几", "吗", "呢"):
        s = s.replace(w, "")
    for w in ("是否正确", "是不是", "对吗", "错吗", "的有", "的是"):
        if s.endswith(w):
            s = s[:-len(w)]
    for w in ("是", "有", "为", "包括"):
        if s.endswith(w):
            s = s[:-len(w)]
    return s

questions = []
seen_stem = {}
stem_keys = {}
for row in questions_raw:
    if len(row) != 6:
        errors.append("题目字段数异常: " + repr(row[:2]))
        continue
    t, stem, aliases, opts, ans, ex = row
    if stem in seen_stem:
        errors.append("题干重复: " + stem[:40])
        continue
    seen_stem[stem] = True
    al = []
    if t in ("C", "M"):
        options = [o.strip() for o in opts.split("|") if o.strip()]
    else:
        options = []
    if "|" in stem or "|" in ex:
        errors.append("题目字段含竖线: " + stem[:40])
    if t == "C":
        if len(options) != 4:
            errors.append("单选题选项数不等于4: " + stem[:40])
        if ans not in "ABCD" or len(ans) != 1:
            errors.append("单选题答案非法: " + stem[:40])
    elif t == "M":
        if len(options) != 4:
            errors.append("多选题选项数不等于4: " + stem[:40])
        if len(set(ans)) < 2 or any(c not in "ABCD" for c in ans):
            errors.append("多选题答案非法: " + stem[:40])
    elif t == "J":
        if ans not in ("对", "错"):
            errors.append("判断题答案非法: " + stem[:40])
    elif t in ("F", "S"):
        if "答案：" not in ex and "解析：" not in ex:
            errors.append("填空/简答题解析缺答案或解析标记: " + stem[:40])
    else:
        errors.append("未知题型: " + t)
    if len(ex) < 20:
        errors.append("题目解析过短: " + stem[:40])
    k = norm_stem(stem)
    if k in stem_keys:
        errors.append("归一化冲突: " + stem[:40])
    stem_keys[k] = (t, ans, stem)
    questions.append({"type": t, "typeName": TYPE_NAME[t], "stem": stem,
                      "aliases": al, "options": options, "answer": ans, "explanation": ex})

# 生成无冲突短问法别名（只给 C/J 客观题，且不与任何题干键冲突）
used = set(stem_keys.keys())
alias_cnt = 0
for q in questions:
    if q["type"] not in ("C", "J"):
        continue
    a = short_alias(q["stem"])
    if not a or len(a) < 4 or a == q["stem"] or a[-1] in "不没非无未要的":
        continue
    ak = norm_stem(a)
    if ak in used:
        continue
    used.add(ak)
    q["aliases"] = [a]
    alias_cnt += 1

print("校验错误数:", len(errors))
for e in errors[:30]:
    print("  ERR:", e)
if errors:
    sys.exit(1)

bank = {
    "meta": {
        "title": "英语智能体题库",
        "description": "精确命中题库：题型|题干|选项|答案|解析。同义题干见 aliases。覆盖小学至大学全学段。",
        "version": 1,
        "count": len(questions),
    },
    "questions": questions,
}
pts = {
    "meta": {
        "title": "英语智能体知识点库",
        "description": "模糊检索知识点：主题|别名|分类|详细解析。覆盖小学至大学全学段。",
        "version": 1,
        "count": len(points),
    },
    "points": points,
}

qjson = os.path.join(ROOT, "knowledge", "questions", "english_bank.json")
pjson = os.path.join(ROOT, "knowledge", "points", "english_points.json")
qtxt = os.path.join(ROOT, "knowledge", "questions", "english_bank.txt")
ptxt = os.path.join(ROOT, "knowledge", "points", "english_points.txt")

with io.open(qjson, "w", encoding="utf-8", newline="\n") as f:
    json.dump(bank, f, ensure_ascii=False, indent=2)
    f.write("\n")
with io.open(pjson, "w", encoding="utf-8", newline="\n") as f:
    json.dump(pts, f, ensure_ascii=False, indent=2)
    f.write("\n")

# txt 快照（与 C++ / 网页 kbParse 同源格式）
qheader = [
    "# 英语智能体题库（纯文本，UTF-8，无 BOM）",
    "#",
    "# 一行一题，字段用竖线 | 分隔，# 开头的行为注释，空行忽略：",
    "#",
    "#     题型|题干(;;同义题干)|选项(;分隔)|答案|解析",
    "#",
]
qlines = list(qheader)
for q in questions:
    stem_field = q["stem"] + (";;" + ";".join(q["aliases"]) if q["aliases"] else "")
    qlines.append("|".join([q["type"], stem_field, ";".join(q["options"]), q["answer"], q["explanation"]]))
with io.open(qtxt, "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(qlines) + "\n")

pheader = [
    "# 英语智能体知识点库（纯文本，UTF-8，无 BOM）",
    "#",
    "# 一行一个知识点，字段用竖线 | 分隔，# 开头为注释，空行忽略：",
    "#",
    "#     主题|别名(用 ; 隔开)|分类|详细解析",
    "#",
]
plines = list(pheader)
for p in points:
    plines.append("|".join([p["topic"], ";".join(p["aliases"]), p["category"], p["detail"]]))
with io.open(ptxt, "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(plines) + "\n")

print("题库:", len(questions), "题 |", dict(Counter(q["type"] for q in questions)))
print("知识点:", len(points), "条 |", dict(Counter(p["category"].split("·")[0] for p in points)))
print("带别名题:", len([q for q in questions if q["aliases"]]))
print("平均题目解析:", sum(len(q["explanation"]) for q in questions) // len(questions), "字")
print("平均知识点详解:", sum(len(p["detail"]) for p in points) // len(points), "字")
