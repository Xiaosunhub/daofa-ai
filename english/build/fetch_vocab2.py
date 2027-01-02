#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""补抓分级词表、音标、柯林斯与 ECDICT 精简英汉词典。令牌仅从环境变量读取。"""
import base64
import json
import os
import time
import urllib.parse
import urllib.request

TOKEN = os.environ.get("GITHUB_TOKEN", "")
RAW = os.path.join(os.path.dirname(__file__), "raw")
os.makedirs(RAW, exist_ok=True)
API = "https://api.github.com"


def api(path, retry=10):
    for i in range(retry):
        try:
            req = urllib.request.Request(API + path, headers={
                "Authorization": "Bearer " + TOKEN,
                "Accept": "application/vnd.github+json",
                "User-Agent": "daofa-vocab-builder",
            })
            with urllib.request.urlopen(req, timeout=120) as r:
                return json.loads(r.read().decode("utf-8"))
        except Exception as e:
            print("  retry", i + 1, type(e).__name__, str(e)[:70], flush=True)
            time.sleep(2 + min(i, 5) * 2)
    return None


def grab(repo, path, out):
    dst = os.path.join(RAW, out)
    if os.path.exists(dst) and os.path.getsize(dst) > 2000:
        print("cached", out, os.path.getsize(dst), flush=True)
        return
    q = urllib.parse.quote(path)
    print("fetch", repo, path, flush=True)
    meta = api(f"/repos/{repo}/contents/{q}")
    if not meta or "sha" not in meta:
        print("META FAIL", out, flush=True)
        return
    blob = api(f"/repos/{repo}/git/blobs/{meta['sha']}")
    if not blob or "content" not in blob:
        print("BLOB FAIL", out, flush=True)
        return
    try:
        text = base64.b64decode(blob["content"]).decode("utf-8", errors="replace")
    except Exception as e:
        print("DECODE FAIL", out, e, flush=True)
        return
    with open(dst, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("  saved", out, len(text), "chars", flush=True)


TARGETS = [
    ("KyleBing/english-vocabulary", "6 托福-乱序.txt", "toefl.txt"),
    ("KyleBing/english-vocabulary", "7 SAT-乱序.txt", "sat.txt"),
    ("huang9987/-json-", "CET-4.js", "cet4_phonetic.js"),
    ("cd155/collins-vocabulary", "lists/collins.csv", "collins.csv"),
    ("weirany/ecdict_json_import", "words_frq_only_one_trans_final.json", "ecdict_frq_final.json"),
    ("weirany/ecdict_json_import", "words_frq_only_one_trans.json", "ecdict_frq.json"),
]

for repo, path, out in TARGETS:
    grab(repo, path, out)
print("ALL DONE", flush=True)
