#!/usr/bin/env python3
"""Small end-to-end acceptance suite for the Mini-C CLI."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CASES = [
    ("int main(){return 0;}", 0),
    ("int main(){int x=4;return x;}", 0),
    ("int f(int a){return a;} int main(){return f(2);}", 0),
    ("int main(){int x=1+2*3;return x;}", 0),
    ("int main(){if(true)return 1;else return 0;}", 0),
    ("int main(){while(false){return 1;}return 0;}", 0),
    ("float main(){float x=1.5;return x;}", 0),
    ("bool main(){bool x=true;return x;}", 0),
    ("int g; int main(){g=3;return g;}", 0),
    ("int main(){int x;{int y=2;}return 0;}", 0),
    ("int main(){return missing;}", 1),
    ("int main(){int x;int x;return 0;}", 1),
    ("int main(){int x=true;return 0;}", 1),
    ("int main(){bool x; x=1;return 0;}", 1),
    ("int main(){return true < false;}", 1),
    ("bool main(){int a=2;int b=3;bool x=a!=b;bool y=a<=b;bool z=b>=a;return x==y;}", 0),
    ("bool main(){float a=1.5;float b=2.5;return a<=b;}", 0),
    ("int main(){bool x=true;return x<=true;}", 1),
    ("int f(int a){return a;} int main(){return f();}", 1),
    ("int f(int a){return a;} int main(){return f(true);}", 1),
    ("int main(){return true;}", 1),
    ("int main(){int x=;return x;}", 1),
    ("int main(){@ return 0;}", 1),
]

subprocess.run(["make", "-s"], cwd=ROOT, check=True)
passed = 0
with tempfile.TemporaryDirectory() as tmp:
    for i, (source, expected) in enumerate(CASES, 1):
        path = Path(tmp) / f"case{i}.mc"
        path.write_text(source)
        result = subprocess.run([str(ROOT / "build/minic"), str(path)], capture_output=True, text=True)
        actual = 0 if result.returncode == 0 else 1
        if actual != expected:
            raise SystemExit(f"case {i} expected exit class {expected}, got {actual}: {result.stderr.strip()}")
        passed += 1
print(f"{passed}/{len(CASES)} compiler cases passed")
