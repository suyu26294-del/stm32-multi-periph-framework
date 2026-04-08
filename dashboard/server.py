#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
import subprocess
import threading
from http import HTTPStatus
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlparse


ROOT = Path(__file__).resolve().parents[1]
STATIC_DIR = ROOT / "dashboard" / "static"
RESULTS_DIR = ROOT / "tools" / "results"
LATEST_SUMMARY = RESULTS_DIR / "latest_summary.json"
LATEST_TIMELINE = RESULTS_DIR / "latest_timeline.json"
LATEST_STATUS = RESULTS_DIR / "latest_status.json"
BENCH = ROOT / "tools" / "bench" / "run_bench.py"


class State:
    process: subprocess.Popen[str] | None = None
    lock = threading.Lock()


def read_json(path: Path, fallback: dict | list) -> dict | list:
    if not path.exists():
        return fallback
    return json.loads(path.read_text(encoding="utf-8"))


class DashboardHandler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(STATIC_DIR), **kwargs)

    def _send_json(self, payload: dict | list, status: HTTPStatus = HTTPStatus.OK) -> None:
        body = json.dumps(payload).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self) -> None:
        parsed = urlparse(self.path)
        if parsed.path == "/api/summary":
            self._send_json(read_json(LATEST_SUMMARY, {"scenarios": [], "overall_pass": False}))
            return
        if parsed.path == "/api/timeline":
            self._send_json(read_json(LATEST_TIMELINE, []))
            return
        if parsed.path == "/api/status":
            self._send_json(read_json(LATEST_STATUS, {"state": "idle"}))
            return
        if parsed.path == "/":
            self.path = "/index.html"
        super().do_GET()

    def do_POST(self) -> None:
        parsed = urlparse(self.path)
        if parsed.path != "/api/run":
            self._send_json({"error": "not found"}, HTTPStatus.NOT_FOUND)
            return

        with State.lock:
            if State.process is not None and State.process.poll() is None:
                self._send_json({"state": "busy"}, HTTPStatus.CONFLICT)
                return
            State.process = subprocess.Popen(["python3", str(BENCH)], cwd=str(ROOT))
        self._send_json({"state": "started"})


def main() -> int:
    parser = argparse.ArgumentParser(description="Serve benchmark results and a local dashboard UI.")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8000)
    args = parser.parse_args()

    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    server = ThreadingHTTPServer((args.host, args.port), DashboardHandler)
    print(f"dashboard listening on http://{args.host}:{args.port}")
    server.serve_forever()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
