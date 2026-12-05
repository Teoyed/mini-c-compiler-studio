#!/usr/bin/env python3
"""Local HTTP adapter for the Mini-C compiler CLI."""
import json
import os
import subprocess
import tempfile
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
COMPILER = ROOT / "build" / "minic"
MAX_SOURCE_BYTES = 256_000


class Handler(BaseHTTPRequestHandler):
    def _send(self, status, payload):
        body = json.dumps(payload).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "http://127.0.0.1:8000")
        self.end_headers()
        self.wfile.write(body)

    def do_OPTIONS(self):
        self.send_response(204)
        self.send_header("Access-Control-Allow-Origin", "http://127.0.0.1:8000")
        self.send_header("Access-Control-Allow-Methods", "POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")
        self.end_headers()

    def do_POST(self):
        if self.path != "/api/compile":
            self._send(404, {"error": "not_found"})
            return
        if self.headers.get_content_type() != "application/json":
            self._send(415, {"error": "content_type_must_be_application_json"})
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if length <= 0 or length > MAX_SOURCE_BYTES:
                self._send(413, {"error": "source_size_limit", "limit": MAX_SOURCE_BYTES})
                return
            raw = self.rfile.read(length)
            if len(raw) != length:
                self._send(400, {"error": "incomplete_request_body"})
                return
            data = json.loads(raw)
            if not isinstance(data, dict):
                self._send(400, {"error": "request_must_be_json_object"})
                return
            source = data.get("source")
            if not isinstance(source, str):
                self._send(400, {"error": "source_must_be_string"})
                return
            requested_stage = data.get("stage")
            stages_order = ["tokens", "ast", "ast_dot", "semantic", "symbols", "ir", "assembly"]
            if requested_stage is not None and requested_stage not in stages_order:
                self._send(400, {"error": "unknown_stage", "allowed": stages_order})
                return
        except (ValueError, json.JSONDecodeError):
            self._send(400, {"error": "invalid_json"})
            return
        if not COMPILER.exists():
            self._send(503, {"error": "compiler_not_built", "hint": "Run make first"})
            return
        with tempfile.NamedTemporaryFile("w", suffix=".mc", encoding="utf-8", delete=True) as f:
            f.write(source)
            f.flush()
            if requested_stage in ("tokens", "ast", "ast_dot"):
                flag = {"tokens":"--tokens", "ast":"--ast", "ast_dot":"--ast-dot"}[requested_stage]
                try:
                    stage = subprocess.run([str(COMPILER), flag, f.name], cwd=ROOT, capture_output=True, text=True, timeout=5)
                except subprocess.TimeoutExpired:
                    self._send(408, {"error":"stage_timeout","stage":requested_stage})
                    return
                if stage.returncode:
                    self._send(200, {"ok":False,"stage":requested_stage,"diagnostics":stage.stderr.splitlines()})
                elif requested_stage == "ast":
                    self._send(200, {"ok":True,"stage":requested_stage,"ast":json.loads(stage.stdout),"diagnostics":[]})
                else:
                    self._send(200, {"ok":True,"stage":requested_stage,requested_stage:stage.stdout,"diagnostics":[]})
                return
            try:
                result = subprocess.run([str(COMPILER), f.name], cwd=ROOT, capture_output=True, text=True, timeout=5)
            except subprocess.TimeoutExpired:
                self._send(408, {"error": "compile_timeout"})
                return
            if result.returncode:
                if requested_stage == "semantic":
                    self._send(200, {"ok": False, "stage":"semantic", "diagnostics": result.stderr.splitlines()})
                else:
                    self._send(200, {"ok": False, "diagnostics": result.stderr.splitlines(), "ast": None})
                return
            if requested_stage == "semantic":
                self._send(200, {"ok":True,"stage":"semantic","semantic":"No semantic diagnostics.","diagnostics":[]})
                return
            try:
                ast = json.loads(result.stdout)
            except json.JSONDecodeError:
                self._send(500, {"error": "invalid_compiler_output"})
                return
            stages = {}
            commands = (("tokens", "--tokens"), ("symbols", "--symbols"), ("ir", "--ir"), ("assembly", "--asm"), ("ast_dot", "--ast-dot"))
            selected = [item for item in commands if requested_stage is None or item[0] == requested_stage]
            for name, flag in selected:
                try:
                    stage = subprocess.run([str(COMPILER), flag, f.name], cwd=ROOT, capture_output=True, text=True, timeout=5)
                except subprocess.TimeoutExpired:
                    stages[name] = None
                    continue
                stages[name] = stage.stdout if stage.returncode == 0 else None
            self._send(200, {"ok": True, "diagnostics": [], "ast": ast, **stages})

    def log_message(self, fmt, *args):
        pass


if __name__ == "__main__":
    os.chdir(ROOT)
    HTTPServer(("127.0.0.1", 8765), Handler).serve_forever()
