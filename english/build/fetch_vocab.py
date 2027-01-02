#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""从 GitHub API 抓取公开分级词表，保存到 english/build/raw/。
令牌仅从环境变量 GITHUB_TOKEN 读取，不写入任何文件。"""
import base64
import json
import os
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

TOKEN = os.environ.get("GITHUB_TOKEN", "")
RAW = os.path.join(os.path.dirname(__file__), "raw")
os.makedirs(RAW, exist_ok=True)
API = "https://api.github.com"


def api(path, retry=4):
    url = API + path
    for i in range(retry):
        try:
            req = urllib.request.Request(url, headers={
                "Authorization": "Bearer " + TOKEN,
                "Accept": "application/vnd.github+json",
                "User-Agent": "daofa-vocab-builder",
            })
            with urllib.request.urlopen(req, timeout=90) as r:
                return json.loads(r.read().decode("utf-8"))
        except Exception as e:
            print("  retry", i + 1, type(e).__name__, str(e)[:80], flush=True)
            time.sleep(2 + 2 * i)
    return None


def get_text_file(repo, path, out_name):
    out = os.path.join(RAW, out_name)
    if os.path.exists(out) and os.path.getsize(out) > 1000:
        print("cached", out_name, os.path.getsize(out), flush=True)
        return True
    q = urllib.parse.quote(path)
    meta = api(f"/repos/{repo}/contents/{q}")
    if not meta or "sha" not in meta:
        print("META FAIL", repo, path, meta, flush=True)
        return False
    sha = meta["sha"]
    size = meta.get("size", 0)
    print("fetch", repo, path, size, "bytes", flush=True)
    blob = api(f"/repos/{repo}/git/blobs/{sha}")
    if not blob or "content" not in blob:
        print("BLOB FAIL", repo, path, blob, flush=True)
        return False
    try:
        data = base64.b64decode(blob["content"])
        text = data.decode("utf-8", errors="replace")
    except Exception as e:
        print("DECODE FAIL", path, e, flush=True)
        return False
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("  saved", out_name, len(text), "chars", len(text.splitlines()), "lines", flush=True)
    return True


TARGETS = [
    ("KyleBing/english-vocabulary", "1 初中-乱序.txt", "junior.txt"),
    ("KyleBing/english-vocabulary", "2 高中-乱序.txt", "senior.txt"),
    ("KyleBing/english-vocabulary", "3 四级-乱序.txt", "cet4.txt"),
    ("KyleBing/english-vocabulary", "4 六级-乱序.txt", "cet6.txt"),
    ("KyleBing/english-vocabulary", "5 考研-乱序.txt", "kaoyan.txt"),
    ("KyleBing/english-vocabulary", "6 托福-乱序.txt", "toefl.txt"),
    ("KyleBing/english-vocabulary", "7 SAT-乱序.txt", "sat.txt"),
    ("huang9987/-json-", "CET-4.js", "cet4_phonetic.js"),
    ("huang9987/-json-", "CET-6.js", "cet6_phonetic.js"),
    ("cd155/collins-vocabulary", "collins.txt", "collins.txt"),
]


def main():
    ok = 0
    for repo, path, out in TARGETS:
        if get_text_file(repo, path, out):
            ok += 1
    print("DONE", ok, "/", len(TARGETS), flush=True)


if __name__ == "__main__":
    main()
