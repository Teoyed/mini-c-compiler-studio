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
    ("bool main(){bool a=true;bool b=false;return a&& !b || b;}", 0),
    ("bool main(){return true || false && false;}", 0),
    ("int main(){return !1;}", 1),
    ("int f(int a); int f(int b); int main(){return f(1);} int f(int x){return x;}", 0),
    ("int fact(int n){if(n==0)return 1;return n*fact(n-1);} int main(){return fact(3);}", 0),
    ("int main(){return later(1);} int later(int value){return value;}", 1),
    ("int f(int a); float f(int a){return 1.0;} int main(){return 0;}", 1),
    ("int f(int a); int f(float a){return 1;} int main(){return 0;}", 1),
    ("int f(int a){return a;} int f(int b){return b;}", 1),
    ("int f(int a, bool a); int main(){return 0;}", 1),
    ("float main(){float value=1;value=2;return 3;}", 0),
    ("float widen(float value); float main(){return widen(2);} float widen(float x){return x;}", 0),
    ("float main(){int value=2;return value+0.5;}", 0),
    ("bool main(){int whole=1;float real=1.0;return whole==real && whole<real+1;}", 0),
    ("int main(){float value=1.5;return value;}", 1),
    ("int take(int value); int main(){return take(1.5);} int take(int x){return x;}", 1),
    ("int side(){return 2;} int main(){int x=4;int y=x+0;return y;}", 0),
    ("int main(){while(true){}return 0;}", 0),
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

ir_result = subprocess.run(
    [str(ROOT / "build/minic"), "--ir", str(ROOT / "tests/logical_short_circuit.mc")],
    capture_output=True,
    text=True,
)
if ir_result.returncode != 0:
    raise SystemExit(f"short-circuit fixture failed: {ir_result.stderr.strip()}")
lines = ir_result.stdout.splitlines()
branch = next((i for i, line in enumerate(lines) if line.startswith("if t") and " goto " in line), None)
if branch is None:
    raise SystemExit("short-circuit IR did not branch on the left operand")
right_label = lines[branch].split()[-1] + ":"
and_label = next((i for i, line in enumerate(lines) if line == right_label), None)
calls = [i for i, line in enumerate(lines) if "call mark" in line]
or_branch = next((i for i, line in enumerate(lines) if i > calls[0] and line.startswith("if t") and " goto " in line), None)
or_label = lines[or_branch].split()[-1] + ":" if or_branch is not None else None
or_target = next((i for i, line in enumerate(lines) if line == or_label), None)
if (and_label is None or len(calls) != 2 or or_branch is None or or_target is None
        or not branch < and_label < calls[0] < or_branch < calls[1] < or_target):
    raise SystemExit("short-circuit IR did not guard both right operands")
precedence = subprocess.run(
    [str(ROOT / "build/minic"), "--ir", str(ROOT / "tests/logical_precedence.mc")],
    capture_output=True,
    text=True,
)
if precedence.returncode != 0 or "return true" not in precedence.stdout:
    raise SystemExit("logical operator precedence or constant folding is incorrect")
print("short-circuit IR check passed")

prototype_ir = subprocess.run(
    [str(ROOT / "build/minic"), "--ir", str(ROOT / "tests/prototypes.mc")],
    capture_output=True,
    text=True,
    check=True,
).stdout
if prototype_ir.count("sum:") != 1:
    raise SystemExit("prototype unexpectedly generated a function body")
