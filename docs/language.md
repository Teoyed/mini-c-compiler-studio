# Mini-C Language: Initial Specification

Status: current implemented subset.

## Goals and boundaries

Mini-C is a teaching language, not a claim of full C compatibility. Version 0 supports `int`, `float`, and `bool`; global and local variables; functions; blocks; assignments; arithmetic and comparisons; `if`/`else`; `while`; and `return`. Pointers, arrays, structs, preprocessor directives, implicit conversions, and standard library behavior are out of scope unless explicitly added later.

## Lexical conventions

Keywords: `int`, `float`, `bool`, `if`, `else`, `while`, `return`, `true`, `false`.

Identifiers match `[A-Za-z_][A-Za-z0-9_]*`. Integer literals are decimal digit sequences. Float literals contain a decimal point and digits on at least one side. Whitespace and `//` line comments are ignored. Operators: `+ - * / = == != < <= > >= && || !`; punctuation: `; , ( ) { }`. Longest match applies, so multi-character operators are single tokens. Every token and diagnostic carries a source span (file, line, column, end position).

## Grammar (EBNF)

```ebnf
program       = { external } ;
external      = type identifier ( function_tail | [ "=" expression ] ";" ) ;
function_tail = "(" [ parameters ] ")" ( block | ";" ) ;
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
expression    = logical_or ;
logical_or    = logical_and { "||" logical_and } ;
logical_and   = equality { "&&" equality } ;
equality      = relation { ( "==" | "!=" ) relation } ;
relation      = additive { ( "<" | "<=" | ">" | ">=" ) additive } ;
additive      = multiplicative { ( "+" | "-" ) multiplicative } ;
multiplicative= unary { ( "*" | "/" ) unary } ;
unary         = ( "-" | "!" ) unary | primary ;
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
- `int`, `float`, and `bool` are distinct. An `int` value widens implicitly to `float`; narrowing `float` to `int` and numeric-to-`bool` conversions are not implicit.
- Arithmetic operators require numeric operands. Mixed `int`/`float` operands are evaluated as `float`; otherwise the result keeps the common numeric type. Unary `-` requires a numeric operand. Unary `!` and binary `&&`/`||` require `bool` operands and produce `bool`.
- `<`, `<=`, `>`, and `>=` accept numeric operands, promoting a mixed pair to `float`, and produce `bool`. `==` and `!=` accept matching types or mixed numeric types, with the same promotion rule, and produce `bool`.
- `&&` and `||` evaluate left to right with short-circuit behavior: the right operand is skipped when the left operand determines the result.
- `if` and `while` conditions must be `bool`.
- Assignment and initialized declarations require a compatible expression; `int` can initialize or be assigned to `float`.
- Calls require a previously declared function, matching argument count, and compatible argument types; an `int` argument can be passed to a `float` parameter. A function may be prototyped with `type name(parameters);`; recursive calls work inside a definition, and calls to later definitions require a prior prototype. Repeated compatible prototypes are allowed, while conflicting declarations and duplicate definitions are errors. Parameter names are required in prototypes.
- Non-void functions must return a compatible value; an `int` return expression can widen to `float`. `return` is only legal inside a function. All-path return analysis is deferred; the initial checker verifies each return's presence/type but may not prove control-flow completeness.

## Open decisions

The initial language decisions are now implemented. Pointers, arrays, structs, preprocessor directives, and standard library behavior remain out of scope unless added later.
