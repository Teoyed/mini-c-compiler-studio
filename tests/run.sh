#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
make -s
./build/minic tests/valid.mc >/dev/null
./build/minic --tokens tests/valid.mc | grep -q 'INT[[:space:]]int[[:space:]]1:1'
./build/minic --symbols tests/valid.mc | grep -q 'sum[[:space:]]int[[:space:]]function[[:space:]]global'
./build/minic --ir tests/valid.mc | grep -q '^L[0-9][0-9]*:$'
./build/minic --asm tests/valid.mc | grep -q '^CALL sum$'
./build/minic --asm tests/comparisons.mc | grep -q '^SETNE R1$'
./build/minic --asm tests/comparisons.mc | grep -q '^SETLE R1$'
./build/minic --asm tests/comparisons.mc | grep -q '^SETGE R1$'
./build/minic --ir tests/comparisons.mc | grep -q '^notEqual = true$'
./build/minic --tokens tests/comparisons.mc | grep -q 'NE[[:space:]]!=.*:'
./build/minic --tokens tests/comparisons.mc | grep -q 'LE[[:space:]]<=.*:'
./build/minic --tokens tests/comparisons.mc | grep -q 'GE[[:space:]]>=.*:'
./build/minic --asm tests/logical.mc | grep -q '^NOT R1$'
./build/minic --ir tests/logical_precedence.mc | grep -q '^return true$'
[ "$(./build/minic --symbols tests/prototypes.mc | grep -c '^sum[[:space:]]')" -eq 1 ]
./build/minic --ast tests/prototypes.mc | grep -q '"body":null'
./build/minic --ast-dot tests/prototypes.mc | grep -q '^digraph AST'
./build/minic --ir tests/conversions.mc | grep -q 'int_to_float'
[ "$(./build/minic --asm tests/conversions.mc | grep -c '^ITOF R1$')" -ge 5 ]
./build/minic --ir tests/optimizations.mc | grep -q '^sum = x$'
./build/minic --ir tests/optimizations.mc | grep -q '^product = x$'
./build/minic --ir tests/optimizations.mc | grep -q '^quotient = x$'
./build/minic --ir tests/optimizations.mc | grep -q '^t[0-9][0-9]* = call side, 0$'
./build/minic --ir tests/optimizations.mc | grep -q 'int_to_float x'
if ./build/minic --ir tests/optimizations.mc | grep -q 'goto L'; then echo 'constant control flow was not optimized' >&2; exit 1; fi
./build/minic --ir tests/optimizations_infinite.mc | grep -Eq '^goto L[0-9]+$'
if ./build/minic --ir tests/optimizations_infinite.mc | grep -q '^if true goto'; then echo 'constant true loop retained a condition' >&2; exit 1; fi
./build/minic --ast-dot tests/valid.mc | grep -q '^digraph AST'
if ./build/minic tests/invalid_semantic.mc >/dev/null 2>&1; then echo 'semantic error was accepted' >&2; exit 1; fi
if ./build/minic tests/invalid_syntax.mc >/dev/null 2>&1; then echo 'syntax error was accepted' >&2; exit 1; fi
echo 'CLI integration checks passed'
python3 tests/test_cli.py
