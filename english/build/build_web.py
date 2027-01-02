# -*- coding: utf-8 -*-
"""基于主网页模板生成英语智能体网页 english/index.html（内嵌英语 JSON / 行格式数据）。"""
import io, json, os, re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TEMPLATE = os.path.join(ROOT, "web", "index.html")
OUT = os.path.join(ROOT, "english", "index.html")
BANK_JSON = os.path.join(ROOT, "english", "knowledge", "questions", "english_bank.json")
POINTS_JSON = os.path.join(ROOT, "english", "knowledge", "points", "english_points.json")

def esc(s):
    return s.replace("\\", "\\\\").replace("`", "\\`").replace("${", "\\${")

bank_text = io.open(BANK_JSON, encoding="utf-8").read().strip()
points_text = io.open(POINTS_JSON, encoding="utf-8").read().strip()
bank = json.loads(bank_text)
points = json.loads(points_text)

bank_lines = "\n".join(
    "|".join([q["type"], ";;".join([q["stem"]] + (q.get("aliases") or [])),
              ";".join(q.get("options") or []), q["answer"], q.get("explanation", "")])
    for q in bank["questions"]
)
points_lines = "\n".join(
    "|".join([p["topic"], ";".join(p.get("aliases") or []), p.get("category", ""), p["detail"]])
    for p in points["points"]
)

html = io.open(TEMPLATE, encoding="utf-8").read()

# 文案替换
html = html.replace("道法智能体", "英语智能体")
html = html.replace("DAOFA · 离线知识库", "ENGLISH · 离线知识库")
html = html.replace("道法错题本.txt", "英语错题本.txt")
html = html.replace("道法学习人设", "英语学习人设")
html = html.replace("daofa_bank.json", "english_bank.json")
html = html.replace("daofa_bank.txt", "english_bank.txt")
html = html.replace("daofa_points.json", "english_points.json")
html = html.replace("daofa_points.txt", "english_points.txt")
html = html.replace("从 544 道题库里随机抽题", "从 %d 道题库里随机抽题" % len(bank["questions"]))
html = html.replace("「刷题练习」从 501 道客观题随机抽题",
                    "「刷题练习」从 %d 道客观题随机抽题" % sum(1 for q in bank["questions"] if q["type"] in "CMJF"))
html = html.replace('daofa::askAI("如何理解法治精神？")', 'daofa::askAI("如何理解虚拟语气？")')

# 内嵌数据替换
for name, value in (("KB_RAW", bank_lines), ("KB_POINTS_RAW", points_lines),
                    ("KB_BANK_JSON", bank_text), ("KB_POINTS_JSON", points_text)):
    pat = re.compile(r"(const " + name + r" = `)[\s\S]*?(`;)")
    if not pat.search(html):
        raise RuntimeError("未找到常量 " + name)
    html = pat.sub(lambda m: m.group(1) + esc(value) + m.group(2), html, count=1)

io.open(OUT, "w", encoding="utf-8", newline="\n").write(html)
print("已生成 english/index.html：题目 %d 行，知识点 %d 行，大小 %.1f KB" % (
    len(bank["questions"]), len(points["points"]), os.path.getsize(OUT) / 1024))
