#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把 JSON 词汇知识库内嵌进独立单文件 HTML。"""
import json
import os

HERE = os.path.dirname(__file__)
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
VOCAB = os.path.join(ROOT, "english", "knowledge", "vocab")
TPL = os.path.join(HERE, "vocab_template.html")
OUT = os.path.join(ROOT, "english", "vocab.html")


def safe(s):
    return s.replace("<", "\\u003c").replace(">", "\\u003e").replace("\u2028", "\\u2028").replace("\u2029", "\\u2029")


def main():
    core = json.load(open(os.path.join(VOCAB, "english_vocab.json"), encoding="utf-8"))
    allj = json.load(open(os.path.join(VOCAB, "english_vocab_all.json"), encoding="utf-8"))
    rows = [[e["w"], e["p"], e["d"], e["t"], e["c"], e["e"]] for e in core["words"]]
    data = {
        "meta": core["meta"],
        "core": rows,
        "all": "\n".join(allj["words"]),
    }
    payload = safe(json.dumps(data, ensure_ascii=False, separators=(",", ":")))
    tpl = open(TPL, encoding="utf-8").read()
    html = tpl.replace("/*__DATA__*/", "const VOCAB_DATA=" + payload + ";")
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write(html)
    print("生成:", OUT, "%.2f MB" % (os.path.getsize(OUT) / 1048576))
    print("核心词条:", len(rows), "| 全词表:", len(allj["words"]))


if __name__ == "__main__":
    main()
