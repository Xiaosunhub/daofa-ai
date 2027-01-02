#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""抓取专四/专八词书 zip 并提取单词、音标、释义与例句。令牌仅从环境变量读取。"""
import base64
import io
import json
import os
import re
import time
import urllib.request
import zipfile

TOKEN = os.environ.get("GITHUB_TOKEN", "")
RAW = os.path.join(os.path.dirname(__file__), "raw")
API = "https://api.github.com"


def api(path, retry=6):
    for i in range(retry):
        try:
            req = urllib.request.Request(API + path, headers={
                "Authorization": "Bearer " + TOKEN, "Accept": "application/vnd.github+json",
                "User-Agent": "daofa-vocab-builder",
            })
            with urllib.request.urlopen(req, timeout=90) as r:
                return json.loads(r.read().decode("utf-8"))
        except Exception as e:
            print("  retry", i + 1, type(e).__name__, str(e)[:60], flush=True)
            time.sleep(2 + 2 * i)
    return None


def grab(sha, out):
    p = os.path.join(RAW, out)
    if os.path.exists(p) and os.path.getsize(p) > 10000:
        return
    b = api(f"/repos/kajweb/dict/git/blobs/{sha}")
    if not b or "content" not in b:
        print("FAIL", out, flush=True)
        return
    data = base64.b64decode(b["content"])
    with open(p, "wb") as f:
        f.write(data)
    print("saved", out, len(data), flush=True)


def extract(zipname, out_txt):
    p = os.path.join(RAW, zipname)
    words = {}
    with zipfile.ZipFile(io.BytesIO(open(p, "rb").read())) as z:
        for name in z.namelist():
            s = z.read(name).decode("utf-8", errors="replace")
            for ln in s.splitlines():
                ln = ln.strip().rstrip(",")
                if not ln.startswith("{"):
                    continue
                try:
                    item = json.loads(ln)
                except Exception:
                    continue
                w = str(item.get("headWord") or "").strip().lower()
                if not re.match(r"^[a-z][a-z'-]{0,45}$", w):
                    continue
                c = (item.get("content") or {}).get("word") or {}
                body = c.get("content") or {}
                trans = body.get("trans") or []
                defs = []
                for t in trans:
                    if isinstance(t, dict):
                        pos = str(t.get("pos") or "").strip()
                        cn = str(t.get("tranCn") or "").strip()
                        if cn:
                            defs.append((pos + ". " if pos else "") + cn)
                d = "；".join(dict.fromkeys(defs))
                ph = str(body.get("usphone") or body.get("ukphone") or body.get("phone") or "").strip()
                sent = ""
                sents = (body.get("sentence") or {}).get("sentences") or []
                if sents and isinstance(sents[0], dict):
                    sent = str(sents[0].get("sContent") or "").strip()
                prev = words.get(w, {"d": "", "p": "", "e": ""})
                if len(d) > len(prev["d"]):
                    prev["d"] = d
                if ph and not prev["p"]:
                    prev["p"] = "/" + ph + "/"
                if sent and not prev["e"]:
                    prev["e"] = sent
                words[w] = prev
    with open(os.path.join(RAW, out_txt), "w", encoding="utf-8", newline="\n") as f:
        for w, v in words.items():
            f.write(f"{w}\t{v['p']}\t{v['d']}\t{v['e']}\n")
    print(out_txt, "词条:", len(words), "有释义:", sum(1 for v in words.values() if v["d"]), flush=True)


grab("133c9398aa3caed2c3ded008d62ca8edea4fb16f", "Level4_1.zip")
grab("344f3fc531afc69adbef341f8f2969ac8bc26c20", "Level8_1.zip")
extract("Level4_1.zip", "level4.txt")
extract("Level8_1.zip", "level8.txt")
