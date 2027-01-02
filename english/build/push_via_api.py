# -*- coding: utf-8 -*-
"""代理 CONNECT 隧道故障时，经 GitHub Git Data API 同步本地 HEAD 到远端 main。
用法：GITHUB_TOKEN=xxx python english/build/push_via_api.py
令牌只从环境变量读取，不写入文件或仓库。
"""
import base64, io, json, os, subprocess, sys, urllib.request

TOKEN = os.environ.get("GITHUB_TOKEN", "")
if not TOKEN:
    sys.exit("需要环境变量 GITHUB_TOKEN")
REPO = "Xiaosunhub/daofa-ai"
API = "https://api.github.com/repos/" + REPO

def api(method, path, body=None):
    data = json.dumps(body).encode("utf-8") if body is not None else None
    req = urllib.request.Request(API + path, data=data, method=method, headers={
        "Authorization": "Bearer " + TOKEN,
        "Accept": "application/vnd.github+json",
        "Content-Type": "application/json",
        "User-Agent": "daofa-ai-sync",
    })
    with urllib.request.urlopen(req, timeout=60) as r:
        return json.loads(r.read().decode("utf-8"))

ref = api("GET", "/git/ref/heads/main")
remote_sha = ref["object"]["sha"]
remote_commit = api("GET", "/git/commits/" + remote_sha)
base_tree = remote_commit["tree"]["sha"]
print("远端当前:", remote_sha[:12])

# 找出相对远端 commit 的所有变更文件（含新增、修改、删除）
out = subprocess.check_output(["git", "diff", "--name-status", remote_sha, "HEAD"], text=True)
changes = [line.split("\t", 1) for line in out.strip().splitlines() if line.strip()]
print("变更文件数:", len(changes))

tree_entries = []
for status, path in changes:
    if status.startswith("D"):
        tree_entries.append({"path": path, "mode": "100644", "type": "blob", "sha": None})
        continue
    with open(path, "rb") as f:
        content = f.read()
    blob = api("POST", "/git/blobs", {"content": base64.b64encode(content).decode("ascii"), "encoding": "base64"})
    tree_entries.append({"path": path, "mode": "100644", "type": "blob", "sha": blob["sha"]})
print("已上传 blob:", sum(1 for e in tree_entries if e["sha"]), "删除:", sum(1 for e in tree_entries if not e["sha"]))

tree = api("POST", "/git/trees", {"base_tree": base_tree, "tree": tree_entries})
local_msg = subprocess.check_output(["git", "log", "-1", "--format=%B"], text=True).strip()
commit = api("POST", "/git/commits", {"message": local_msg, "tree": tree["sha"], "parents": [remote_sha]})
api("PATCH", "/git/refs/heads/main", {"sha": commit["sha"], "force": False})
print("已同步远端 main:", commit["sha"][:12])
