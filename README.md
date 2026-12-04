# Mini-C Compiler Studio

An educational compiler for a deliberately small C-like language, with a local web interface for inspecting each compilation stage.

## Project goals

- Keep the compiler engine independent from the web UI and usable from the command line.
- Compile Mini-C through lexing, parsing, AST construction, semantic analysis, three-address IR, and illustrative target assembly.
- Expose structured results to a local-only backend API; the frontend presents results and never reimplements compiler rules.
- Make diagnostics traceable to source locations and support an honest step-by-step view of stages that actually ran.

## Planned stack

- Compiler and local API: C++17, Flex, Bison, CMake
- Frontend: React and TypeScript
- Tests and fixtures: Python
- Optional AST/CFG exports: Graphviz

The exact server library and visualization library remain open decisions until the API and first vertical slice are defined.

## Repository layout

```text
docs/                 language and architecture decisions
compiler/             compiler core and CLI
backend/              localhost API adapter
frontend/             web application
tests/                compiler and API fixtures
examples/             Mini-C sample programs
```

## Initial language scope

The first language version targets `int`, `float`, and `bool`; arithmetic `+ - * /`; comparisons `== < >`; variable declarations and assignments; `if`/`else`, `while`, and `return`; functions with parameters; and global, function, and block scopes. The authoritative grammar and type/conversion rules will live in `docs/language.md`.

## Local development

Requirements: CMake 3.16+, a C++17 compiler, Flex, and Bison. Configure with `cmake -S . -B build`, build with `cmake --build build`, then run `./build/minic --tokens examples/hello.mc`. The CLI accepts a source file, prints lexical tokens and a compact AST summary, and reports lexical or syntax errors with locations.

The current vertical slice is intentionally limited to lexing, parsing, and AST construction. Semantic analysis and code generation are planned next.
