#!/usr/bin/env python3
"""HTTP boundary checks; run with permission to bind localhost ports."""
import json
import subprocess
import time
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
subprocess.run(["make", "-s"], cwd=ROOT, check=True)
server = subprocess.Popen(["python3", "backend/server.py"], cwd=ROOT)
base = "http://127.0.0.1:8765/api/compile"

def request(body, content_type="application/json"):
    req = urllib.request.Request(base, data=body, headers={"Content-Type": content_type})
    try:
        with urllib.request.urlopen(req, timeout=4) as response:
            return response.status, json.loads(response.read())
    except urllib.error.HTTPError as error:
        return error.code, json.loads(error.read())

try:
    for _ in range(40):
        try:
            code, data = request(json.dumps({"source":"int main(){return 0;}"}).encode())
            break
        except urllib.error.URLError:
            time.sleep(.1)
    else:
        raise SystemExit("API did not start")
    assert code == 200 and data["ok"]
    for stage in ("tokens", "ast", "ast_dot", "semantic", "symbols", "ir", "assembly"):
        code, staged = request(json.dumps({"source":"int main(){return 0;}","stage":stage}).encode())
        assert code == 200 and staged["ok"] and staged.get(stage) is not None, stage
    code, tokens_for_syntax_error = request(json.dumps({"source":"int main(){int x=;}","stage":"tokens"}).encode())
    assert code == 200 and tokens_for_syntax_error["ok"] and tokens_for_syntax_error.get("tokens")
    code, ast_for_semantic_error = request(json.dumps({"source":"int main(){return missing;}","stage":"ast"}).encode())
    assert code == 200 and ast_for_semantic_error["ok"] and ast_for_semantic_error.get("ast")
    code, semantic_error = request(json.dumps({"source":"int main(){return missing;}","stage":"semantic"}).encode())
    assert code == 200 and not semantic_error["ok"] and semantic_error.get("diagnostics")
    assert request(json.dumps({"source":"","stage":"bogus"}).encode())[0] == 400
    assert request(b"[]")[0] == 400
    assert request(b'{"other":"x"}')[0] == 400
    assert request(b"{}", "text/plain")[0] == 415
    assert request(b'{"source":"' + b"x" * 256001 + b'"}')[0] == 413
    print("16/16 API boundary and stage cases passed")
finally:
    server.terminate()
    server.wait(timeout=3)
