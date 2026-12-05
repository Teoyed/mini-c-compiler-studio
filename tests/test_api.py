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
    assert request(b"[]")[0] == 400
    assert request(b'{"other":"x"}')[0] == 400
    assert request(b"{}", "text/plain")[0] == 415
    assert request(b'{"source":"' + b"x" * 256001 + b'"}')[0] == 413
    print("5/5 API boundary cases passed")
finally:
    server.terminate()
    server.wait(timeout=3)
