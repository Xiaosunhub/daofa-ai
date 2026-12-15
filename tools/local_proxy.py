#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Local OpenAI-compatible relay for the 道法智能体 web page.

Why: BigModel / Z.ai do not answer the browser CORS preflight for POST
/chat/completions, so a pure front-end fetch ends with "Failed to fetch".
This tiny server runs on 127.0.0.1:8787, accepts browser requests with full
CORS headers, and forwards them to the real platform. The API Key stays in
the browser; this process only relays the Authorization header.

Usage:
    python tools/local_proxy.py
    python tools/local_proxy.py --base https://api.z.ai/api/paas/v4 --port 8787

Then in the web page choose "本地代理（浏览器推荐）" and paste your Key.
"""

import argparse
import json
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen

DEFAULT_BASE = "https://open.bigmodel.cn/api/paas/v4"
TIMEOUT = 300


class RelayHandler(BaseHTTPRequestHandler):
    server_version = "DaofaRelay/1.0"
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):
        # Keep the console readable; failures are still printed by _relay.
        if "--verbose" in sys.argv:
            super().log_message(fmt, *args)

    def _cors(self):
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header(
            "Access-Control-Allow-Headers",
            "Authorization, Content-Type, X-Daofa-Base",
        )
        self.send_header("Access-Control-Max-Age", "86400")

    def do_OPTIONS(self):
        self.send_response(204)
        self._cors()
        self.send_header("Content-Length", "0")
        self.end_headers()

    def _upstream(self):
        # The browser may override the upstream per preset via X-Daofa-Base.
        base = self.headers.get("X-Daofa-Base") or self.server.upstream
        return base.rstrip("/")

    def do_GET(self):
        path = self.path.split("?", 1)[0].rstrip("/")
        if path.endswith("/models"):
            self._relay("GET", "/models", None)
        else:
            self._json(404, {"error": {"message": "only GET /v1/models is supported"}})

    def do_POST(self):
        path = self.path.split("?", 1)[0]
        if path.endswith("/chat/completions") or path.endswith("/chat/completions/"):
            try:
                size = int(self.headers.get("Content-Length", "0") or "0")
            except ValueError:
                size = 0
            body = self.rfile.read(size) if size > 0 else b"{}"
            self._relay("POST", "/chat/completions", body)
        else:
            self._json(404, {"error": {"message": "only POST /v1/chat/completions is supported"}})

    def _json(self, status, obj):
        data = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self._cors()
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def _relay(self, method, upstream_path, body):
        url = self._upstream() + upstream_path
        headers = {}
        auth = self.headers.get("Authorization")
        if auth:
            headers["Authorization"] = auth
        if body is not None:
            headers["Content-Type"] = "application/json"

        req = Request(url, data=body, headers=headers, method=method)
        try:
            resp = urlopen(req, timeout=TIMEOUT)
        except HTTPError as exc:
            data = exc.read()
            self.send_response(exc.code)
            self._cors()
            self.send_header("Content-Type", exc.headers.get("Content-Type", "application/json"))
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
            return
        except URLError as exc:
            print("upstream unreachable: %s (%s)" % (url, exc.reason), file=sys.stderr)
            self._json(502, {"error": {"message": "无法连接上游 %s：%s" % (url, exc.reason)}})
            return

        self.send_response(200)
        self._cors()
        self.send_header("Content-Type", resp.headers.get("Content-Type", "application/json"))
        # No Content-Length: SSE streams have no known size.
        self.end_headers()
        try:
            while True:
                chunk = resp.read(4096)
                if not chunk:
                    break
                self.wfile.write(chunk)
                self.wfile.flush()
        except (BrokenPipeError, ConnectionResetError):
            pass
        finally:
            resp.close()


def main():
    parser = argparse.ArgumentParser(description="道法智能体本地 OpenAI 兼容代理")
    parser.add_argument("--base", default=DEFAULT_BASE, help="上游 OpenAI 兼容地址")
    parser.add_argument("--port", type=int, default=8787, help="本地端口，默认 8787")
    parser.add_argument("--verbose", action="store_true", help="打印访问日志")
    args = parser.parse_args()

    server = ThreadingHTTPServer(("127.0.0.1", args.port), RelayHandler)
    server.upstream = args.base.rstrip("/")
    print("Daofa relay ready: http://127.0.0.1:%d/v1" % args.port)
    print("Upstream: %s" % server.upstream)
    print("Open the web page, choose '本地代理（浏览器推荐）', paste your API Key, then send.")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nstopped")
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
