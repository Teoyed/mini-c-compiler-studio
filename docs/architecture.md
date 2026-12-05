# Compiler Studio Architecture

## Data flow

```text
Mini-C source -> compiler core -> structured stage results -> localhost API -> web UI
```

The C++ compiler core owns language behavior and remains usable without the UI. The API adapts compiler requests and results; it does not duplicate parsing or semantic rules. The frontend edits source and renders tokens, diagnostics, AST, symbol data, IR, and target output.

## Compiler stages

1. Lexer: tokens with source spans and lexical diagnostics.
2. Parser: syntax diagnostics and AST.
3. Semantic analysis: scoped symbol data and type/name diagnostics.
4. IR generation: three-address instructions with source/AST references where practical.
5. Target generation: documented illustrative assembly, not machine-executable code.

Each stage reports whether it ran, its output, and diagnostics. Later stages are marked skipped when an earlier prerequisite fails. Step-through UI must reflect these real stage boundaries, not simulate progress.

## Simple optimizations

IR generation folds constant arithmetic, comparisons, and boolean expressions. It removes safe identities such as `x + 0`, `x * 1`, and `x / 1`, while retaining the evaluation of non-constant operands that may call functions. Constant `if` branches are reduced to the reachable branch, `while (false)` bodies are omitted, and `while (true)` becomes an unconditional loop.

## Local service boundary

The backend binds only to `127.0.0.1` by default. Compile requests contain source text and optional display/file metadata; responses use versioned JSON structures with stable diagnostic codes and source spans. The compiler does not execute generated output or invoke arbitrary user commands. Resource limits and request-size limits belong at the service boundary.

## First vertical slice

Build a CLI that accepts source text/file and returns tokens, parse status, and a minimal AST in structured JSON. Then wrap that same core with a localhost API and display editor input, compile action, token list, AST, and diagnostics in the frontend. Add semantic analysis and code generation in later increments.

## Illustrative target instruction set

The current `--asm` output uses a teaching ISA: `LOAD`, `STORE`, `ADD`, `SUB`, `MUL`, `DIV`, `CMP`, `SETEQ`, `SETNE`, `SETLT`, `SETLE`, `SETGT`, `SETGE`, `NOT`, `ITOF`, `JMP`, `JNZ`, `PARAM`, `CALL`, and `RET`. Arithmetic/comparison results are in `R1`; function return values are placed in `R0`; `CALL` consumes the most recent `PARAM` values. Logical AND/OR are lowered to conditional branches so their right operands can be skipped. `ITOF` marks implicit integer-to-float widening in this teaching output. This output is descriptive and is not executable machine code.
