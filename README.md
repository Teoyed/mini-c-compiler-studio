# Mini-C Compiler Studio

An educational Mini-C compiler with a local web interface. The C++ compiler owns language behavior; the frontend displays real outputs from each stage.

## Requirements

- C++17 compiler
- Flex 2.6+
- Bison 2.3+
- Python 3.10+ for the local API and acceptance tests
- CMake 3.16+ is optional; GNU Make is sufficient for the verified build

## Build and test

```sh
make -j
./tests/run.sh
```

The CLI integration suite checks lexer/parser output, symbols, IR, assembly, AST Graphviz output, and invalid inputs. It includes 41 acceptance cases plus logical-operator, prototype, conversion, and optimization checks. API boundary checks need permission to bind a local port and can be run separately with `python3 tests/test_api.py`.

## CLI

```sh
./build/minic examples/hello.mc          # AST JSON
./build/minic --tokens examples/hello.mc
./build/minic --ast examples/hello.mc
./build/minic --ast-dot examples/hello.mc
./build/minic --symbols examples/calls.mc
./build/minic --ir examples/hello.mc
./build/minic --asm examples/hello.mc
```

## Run Compiler Studio

Open two terminals in the repository directory. In the first:

```sh
make
python3 backend/server.py
```

In the second:

```sh
python3 -m http.server 8000 --directory frontend
```

Open <http://127.0.0.1:8000>. The API binds only to `127.0.0.1:8765`; its request contract and source-size limit are documented in [docs/api.md](docs/api.md). The **Next stage** control runs Lexer, Parser/AST, AST-DOT, Semantic Analysis, Symbol Table, IR, and assembly separately.

## Current scope

Mini-C supports `int`, `float`, and `bool`; arithmetic, comparison, and logical expressions (`==`, `!=`, `<`, `<=`, `>`, `>=`, `&&`, `||`, `!`); implicit widening from `int` to `float`; variable declarations and assignments; function prototypes, definitions, and calls; `if`/`else`, `while`, and `return`; nested blocks; basic type/name checks; TAC; and illustrative pseudo-assembly. It is an educational subset, not a C implementation. See [docs/language.md](docs/language.md) for the grammar and rules.

The compiler applies constant folding, safe algebraic simplifications, and constant-condition control-flow reduction. For the project design report and a repeatable presentation walkthrough, see [docs/final-report.md](docs/final-report.md) and [docs/demo.md](docs/demo.md).

## Layout

```text
compiler/  C++ AST, Flex lexer, Bison parser, semantic checks, IR and pseudo-assembly
backend/   Local HTTP adapter around the compiler CLI
frontend/  Static browser UI (HTML, CSS, JavaScript)
tests/     CLI acceptance suite and localhost API checks
examples/  Mini-C sample programs
docs/      Language, architecture, and API notes
```
