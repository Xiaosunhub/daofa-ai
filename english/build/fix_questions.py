# -*- coding: utf-8 -*-
"""一次性修正初稿中选项不唯一或题干不严谨的题，保证每题唯一正确答案。"""
import io, os

BASE = os.path.dirname(os.path.abspath(__file__))

FIXES = {
    "下列单词中划线部分读音与 ship 的 sh 相同的是？": (
        "C", "下列哪个单词中 sh 的读音与 ship 相同？", "sh读音相同",
        "chair|watch|chip|fish", "D",
        "ship 中的 sh 读摩擦音 /ʃ/。fish 中的 sh 也读 /ʃ/；chair、watch、chip 中的 ch 读破擦音 /tʃ/。区分 sh /ʃ/ 与 ch /tʃ/ 是小学语音的高频考点，故选 D。"
    ),
    "「六点半」的英语是？": (
        "C", "「六点半」最直接的英语读法是？", "时间表达;six thirty",
        "six thirty|thirty six|six and thirty|six past half", "A",
        "时间可直接按「小时 + 分钟」读数，六点半即 six thirty；也可用 half past six。thirty six 是数字 36，six and thirty 与 six past half 均不合英语习惯，故选 A。"
    ),
    "He is tall and strong. ____ he is, ____ he runs.": (
        "C", "The more you practice, ____ you will become.", "the+比较级",
        "the more confident|more confident|the most confident|confident", "A",
        "「越……越……」用「The + 比较级..., the + 比较级...」结构，前后都要带定冠词 the 且用比较级：The more you practice, the more confident you will become.。B 缺 the，C 是最高级，D 是原级，故选 A。"
    ),
    "His pale face suggests that he ____ ill.": (
        "C", "His pale face suggests that he ____ ill.", "suggest表暗示",
        "be|should be|is|was", "D",
        "suggest 表「表明、暗示」时不用虚拟语气，而按事实用陈述语气；描述过去某一时刻的脸色所反映的情况用 was（若强调现在状态也可用 is，但本句选项以 was 为唯一过去陈述答案）。A 缺谓语，B 是「建议」才用的虚拟式，故选 D。"
    ),
    "The report aims to ____ light on the causes of the phenomenon.": (
        "C", "The report aims to ____ light on the causes of the phenomenon.", "shed light on",
        "shed|make|give|take", "A",
        "固定搭配 shed light on / throw light on 表「阐明、使清楚」，如 shed light on the causes「阐明原因」。make/take light on 不存在；give light on 非固定搭配，故选 A。"
    ),
    "It is important to distinguish ____ facts from opinions.": (
        "C", "We should distinguish ____ facts ____ opinions.", "distinguish between",
        "between;and|from;and|between;from|with;and", "A",
        "「区分 A 与 B」有两种标准表达：distinguish between A and B 或 distinguish A from B，不能混用为 between...from...。本句两空分别填 between 与 and，故选 A。"
    ),
    "The factors ____ the decline in sales are still under investigation.": (
        "C", "The factors ____ the decline in sales are still under investigation.", "contribute to",
        "contributing to|resulting from|amounting to|consisting of", "A",
        "contribute to「促成、导致」，factors contributing to the decline 作后置定语，指「导致销量下滑的因素」。result from 表「由……产生」，因果方向相反（应是 The decline results from these factors）；amount to 总计；consist of 由……组成，故选 A。"
    ),
    "The more carefully you read the abstract, ____ the main argument.": (
        "C", "The more carefully you read the abstract, ____ you will understand the main argument.", "the+比较级",
        "the better|better|the best|more better", "A",
        "「The + 比较级..., the + 比较级...」表「越……越……」，后半句同样须带 the 且用比较级：...the better you will understand...。B 缺 the，C 是最高级，D 双重比较级错误，故选 A。"
    ),
    "Walking through the archives, ____.": (
        "C", "Walking through the archives, ____.", "悬垂修饰语",
        "the old letter was discovered|I discovered the old letter|the old letter caught my eye|no documents were found", "B",
        "Walking through the archives 的逻辑主语必须是「能走进档案室的人」，只有 I 满足；A、C 让 the old letter 作主语，构成悬垂修饰语（dangling modifier）；D 中 no documents 也不能「走路」。故选 B。"
    ),
}

changed = 0
for fn in ("data_primary.py", "data_junior.py", "data_senior_q.py", "data_college_q.py"):
    p = os.path.join(BASE, fn)
    s = io.open(p, encoding="utf-8").read()
    lines = s.split("\n")
    out = []
    for line in lines:
        hit = None
        for stem, fix in FIXES.items():
            if ('"%s"' % stem) in line or ("'%s'" % stem) in line:
                hit = fix
                break
        if hit:
            # 保留原缩进，整行替换为规范的元组写法
            t, st, al, op, ans, ex = hit
            def q(v):
                return '"' + v.replace('\\', '\\\\').replace('"', '\\"') + '"'
            out.append("    (%s, %s, %s, %s, %s, %s)," % (q(t), q(st), q(al), q(op), q(ans), q(ex)))
            changed += 1
        else:
            out.append(line)
    io.open(p, "w", encoding="utf-8").write("\n".join(out))

print("已修正题目数:", changed)
assert changed == len(FIXES), "部分修正未命中，请检查题干"
