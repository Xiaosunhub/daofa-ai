#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""合并公开分级词表，生成英语 JSON 知识库（核心释义词库 + 全英语词表）。

输出：
  english/knowledge/vocab/english_vocab.json      核心带释义词库（含分级、音标、柯林斯星级、词频、例句）
  english/knowledge/vocab/english_vocab_all.json  全英语词表（纯词形数组）
  english/knowledge/vocab/english_vocab.txt       兼容行格式快照
"""
import csv
import json
import os
import re
from collections import Counter

HERE = os.path.dirname(__file__)
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
RAW = os.path.join(HERE, "raw")
OUT = os.path.join(ROOT, "english", "knowledge", "vocab")
os.makedirs(OUT, exist_ok=True)

WORD_RE = re.compile(r"^[a-zA-Z][a-zA-Z'-]{0,45}$")

GRADED = {
    "junior.txt": "初中",
    "senior.txt": "高中",
    "cet4.txt": "CET4",
    "cet6.txt": "CET6",
    "kaoyan.txt": "考研",
    "toefl.txt": "TOEFL",
    "sat.txt": "SAT",
    "ielts.txt": "IELTS",
    "gre.txt": "GRE",
    "level4.txt": "专四",
    "level8.txt": "专八",
    "primary.txt": "小学",
}

COLLINS_TAGS = {
    "zk": "初中", "gk": "高中", "cet4": "CET4", "cet6": "CET6",
    "ky": "考研", "toefl": "TOEFL", "ielts": "IELTS", "gre": "GRE",
}


def read_lines(name):
    p = os.path.join(RAW, name)
    if not os.path.exists(p):
        return []
    with open(p, encoding="utf-8", errors="replace") as f:
        return [ln.strip() for ln in f if ln.strip()]


def clean_word(w):
    w = w.strip().lower().replace("’", "'")
    return w if WORD_RE.match(w) else ""


def entry(words, w):
    return words.setdefault(w, {"w": w, "p": "", "d": "", "t": [], "c": 0, "f": 0, "e": []})


def add_tag(e, tag):
    if tag and tag not in e["t"]:
        e["t"].append(tag)


def parse_graded(words):
    for fname, tag in GRADED.items():
        for ln in read_lines(fname):
            parts = ln.split("\t")
            if len(parts) < 2:
                continue
            w = clean_word(parts[0])
            if not w:
                continue
            if len(parts) >= 4:
                ph, definition, example = parts[1].strip(), parts[2].strip(), parts[3].strip()
            else:
                ph, definition, example = "", parts[1].strip(), ""
            definition = definition.replace("|", "；").replace("\n", " ")
            if not definition:
                continue
            e = entry(words, w)
            add_tag(e, tag)
            if ph and not e["p"]:
                e["p"] = ph if ph.startswith("/") else "/" + ph + "/"
            if example and example not in e["e"] and len(e["e"]) < 2:
                e["e"].append(example[:220])
            if len(definition) > len(e["d"]):
                e["d"] = definition


def parse_collins(words):
    path = os.path.join(RAW, "collins.csv")
    if not os.path.exists(path):
        return 0
    n = 0
    with open(path, encoding="utf-8", errors="replace", newline="") as f:
        for row in csv.DictReader(f):
            w = clean_word(row.get("word") or "")
            if not w:
                continue
            e = entry(words, w)
            try:
                e["c"] = max(e["c"], int(row.get("stars") or 0))
            except ValueError:
                pass
            try:
                e["f"] = max(e["f"], int(row.get("frq") or 0))
            except ValueError:
                pass
            ph = (row.get("phonetic") or "").strip()
            if ph and not e["p"]:
                e["p"] = ph if ph.startswith("/") else "/" + ph + "/"
            trans = (row.get("translation") or "").strip().replace("|", "；")
            if trans and len(trans) > len(e["d"]):
                e["d"] = trans
            add_tag(e, "柯林斯")
            for t in (row.get("tags") or "").split():
                add_tag(e, COLLINS_TAGS.get(t, ""))
            n += 1
    return n


def parse_ecdict(words):
    """ECDICT 词频精简版：42231 条高频词，含词频与中文释义。"""
    n = 0
    for fname in ("ecdict_frq_final.json", "ecdict_frq.json"):
        path = os.path.join(RAW, fname)
        if not os.path.exists(path):
            continue
        try:
            data = json.load(open(path, encoding="utf-8"))
        except Exception as e:
            print("ECDICT 解析失败", fname, e)
            continue
        for item in data:
            w = clean_word(item.get("w") or "")
            if not w:
                continue
            e = entry(words, w)
            try:
                frq = int(item.get("f") or 0)
                if frq > 0:
                    e["f"] = frq if e["f"] == 0 else min(e["f"], frq)
            except (ValueError, TypeError):
                pass
            d = str(item.get("t") or "").strip().replace("|", "；")
            if d and len(d) > len(e["d"]):
                e["d"] = d
            n += 1
    return n


def parse_phonetic_js(words):
    """huang9987 CET-4.js / CET-6.js：NDJSON 风格，含音标与释义。"""
    added = 0
    for fname in ("cet4_phonetic.js", "cet6_phonetic.js"):
        path = os.path.join(RAW, fname)
        if not os.path.exists(path):
            continue
        txt = open(path, encoding="utf-8", errors="replace").read()
        for ln in txt.splitlines():
            ln = ln.strip().rstrip(",").rstrip("]").strip()
            if not ln.startswith("{"):
                continue
            try:
                obj = json.loads(ln)
            except Exception:
                continue
            w = clean_word(str(obj.get("word") or ""))
            if not w:
                continue
            e = entry(words, w)
            ph = str(obj.get("phonetic") or "").strip()
            if ph and not e["p"]:
                e["p"] = ph if ph.startswith("/") or ph.startswith("[") else "/" + ph + "/"
            mean = str(obj.get("meaning") or "").strip().replace("|", "；")
            if mean and len(mean) > len(e["d"]):
                e["d"] = mean
            add_tag(e, "CET4" if "4" in fname else "CET6")
            added += 1
    return added


def parse_all_words(words):
    allset = set(words.keys())
    sources = []
    for fname in ("words_alpha.txt", "words.txt"):
        lines = read_lines(fname)
        if lines:
            n = 0
            for ln in lines:
                w = clean_word(ln.split()[0])
                if w:
                    allset.add(w)
                    n += 1
            sources.append((fname, n))
    return sorted(allset), sources


POS_RE = r"(?:n|v|vt|vi|adj|adv|prep|conj|pron|art|num|int|a)\."


def clean_definition(d):
    """修复部分词表释义中「词性紧连中文」无分隔的问题。"""
    d = re.sub(r"(?<=[\u4e00-\u9fff）)])\s*(?=" + POS_RE + r")", "；", d)
    d = re.sub(r"(" + POS_RE + r")(?=[\u4e00-\u9fff])", r"\1 ", d)
    d = re.sub(r"[ \t]{2,}", " ", d)
    d = re.sub(r"；{2,}", "；", d)
    return d.strip()


def main():
    words = {}
    parse_graded(words)
    parse_collins(words)
    parse_ecdict(words)
    print("合并去重词条:", len(words), "| 音标补充:", parse_phonetic_js(words), flush=True)
    all_words, sources = parse_all_words(words)
    print("全英语词表:", len(all_words), "来源:", sources, flush=True)

    for e in words.values():
        if e["d"]:
            e["d"] = clean_definition(e["d"])

    core = [e for e in words.values() if e["d"]]
    # 高频词优先，保证浏览/测验前部是有用词汇
    core.sort(key=lambda e: (e["f"] or 10**9, -len(e["t"]), -e["c"], e["w"]))

    tag_counts = Counter()
    for e in core:
        for t in e["t"]:
            tag_counts[t] += 1

    meta = {
        "name": "英语全词库 JSON 知识库",
        "description": "分级词表（小学至专八 / CET4 / CET6 / 考研 / IELTS / TOEFL / SAT / GRE / 柯林斯）+ 全英语词表",
        "coreCount": len(core),
        "allWordCount": len(all_words),
        "levels": dict(tag_counts),
        "sources": [
            "KyleBing/english-vocabulary", "huang9987/-json-",
            "cd155/collins-vocabulary", "weirany/ecdict_json_import", "dwyl/english-words"
        ],
    }
    with open(os.path.join(OUT, "english_vocab.json"), "w", encoding="utf-8") as f:
        json.dump({"meta": meta, "words": core}, f, ensure_ascii=False, separators=(",", ":"))
    with open(os.path.join(OUT, "english_vocab_all.json"), "w", encoding="utf-8") as f:
        json.dump({"meta": {"count": len(all_words)}, "words": all_words}, f, ensure_ascii=False, separators=(",", ":"))
    with open(os.path.join(OUT, "english_vocab.txt"), "w", encoding="utf-8") as f:
        f.write("# 英语全词库 word|phonetic|definition|tags|collins|freq|examples\n")
        for e in core:
            f.write("|".join([e["w"], e["p"], e["d"], ";".join(e["t"]), str(e["c"]), str(e["f"]), " ;; ".join(e["e"])]) + "\n")
    print("核心词条:", len(core), "| 分级分布:", dict(tag_counts), flush=True)
    print("输出:", OUT, flush=True)


if __name__ == "__main__":
    main()
