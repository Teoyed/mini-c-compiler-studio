# Mini-C Language: Initial Specification

Status: draft for the first vertical slice.

## Goals and boundaries

Mini-C is a teaching language, not a claim of full C compatibility. Version 0 supports `int`, `float`, and `bool`; global and local variables; functions; blocks; assignments; arithmetic and comparisons; `if`/`else`; `while`; and `return`. Pointers, arrays, structs, preprocessor directives, implicit conversions, and standard library behavior are out of scope unless explicitly added later.

## Lexical conventions

Keywords: `int`, `float`, `bool`, `if`, `else`, `while`, `return`, `true`, `false`.

Identifiers match `[A-Za-z_][A-Za-z0-9_]*`. Integer literals are decimal digit sequences. Float literals contain a decimal point and digits on at least one side. Whitespace and `//` line comments are ignored. Operators: `+ - * / = == != < <= > >=`; punctuation: `; , ( ) { }`. Longest match applies, so `<=` and `!=` are single tokens. Every token and diagnostic carries a source span (file, line, column, end position).

## Grammar (EBNF)

```ebnf
program       = { external } ;
external      = type identifier ( function_tail | [ "=" expression ] ";" ) ;
function_tail = "(" [ parameters ] ")" block ;
parameters    = parameter { "," parameter } ;
parameter     = type identifier ;
type          = "int" | "float" | "bool" ;
block         = "{" { declaration | statement } "}" ;
declaration   = type identifier [ "=" expression ] ";" ;
statement     = block | identifier "=" expression ";"
              | "if" "(" expression ")" statement [ "else" statement ]
              | "while" "(" expression ")" statement
              | "return" [ expression ] ";"
              | expression ";" ;
expression    = equality ;
equality      = relation { ( "==" | "!=" ) relation } ;
relation      = additive { ( "<" | "<=" | ">" | ">=" ) additive } ;
additive      = multiplicative { ( "+" | "-" ) multiplicative } ;
multiplicative= unary { ( "*" | "/" ) unary } ;
unary         = [ "+" | "-" ] unary | primary ;
primary       = integer | float | "true" | "false" | identifier
              | identifier "(" [ arguments ] ")"
              | "(" expression ")" ;
arguments     = expression { "," expression } ;
```

Function calls are expressions. The expression-statement form permits calls; other expression statements may be rejected semantically. Assignment is a statement, not an expression. A function body is a block. This grammar intentionally resolves the dangling `else` to the nearest unmatched `if`.

## Initial semantic rules

- Names are case-sensitive. A declaration is visible from its declaration point to the end of its lexical scope.
- Lookup searches the innermost scope outward. A declaration may not repeat a name in the same scope; an inner scope may shadow an outer name.
- Function names share the global namespace with global variables. Function overloading is not supported.
- Parameters are declared in the function's outermost body scope. Nested blocks create scopes.
- `int`, `float`, and `bool` are distinct. No implicit conversions are allowed in version 0.
- Arithmetic operators require numeric operands of the same type and produce that type. Unary `+`/`-` require a numeric operand.
- `<`, `<=`, `>`, and `>=` require matching numeric operands and produce `bool`. `==` and `!=` require matching operand types and produce `bool`.
- `if` and `while` conditions must be `bool`.
- Assignment and initialized declarations require an expression matching the declared/target type.
- Calls require a declared function, matching argument count, and matching argument types. Calls to functions declared later are allowed only if a prior prototype is added; prototypes are not in the initial grammar, so declaration order applies.
- Non-void functions must return a value of their declared type. `return` is only legal inside a function. All-path return analysis is deferred; the initial checker verifies each return's presence/type but may not prove control-flow completeness.

## Open decisions

Remaining language decisions are whether to add prototypes, logical operators, and implicit `int` to `float` conversion. Keep the first vertical slice narrow until lexer, parser, AST, and source spans work end-to-end.
