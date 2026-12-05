#pragma once
#include <memory>
#include <string>
#include <vector>

namespace minic {
struct Node { int line=0,column=0; virtual ~Node() = default; virtual std::string json() const = 0; };
using NodePtr = std::shared_ptr<Node>;
struct Expr : Node {};
struct Stmt : Node {};
struct Literal final : Expr { std::string value; explicit Literal(std::string v): value(std::move(v)) {} std::string json() const override; };
struct Identifier final : Expr { std::string name; explicit Identifier(std::string n): name(std::move(n)) {} std::string json() const override; };
struct Call final : Expr { std::string name; std::vector<NodePtr> args; explicit Call(std::string n):name(std::move(n)){} std::string json() const override; };
struct Binary final : Expr { std::string op; NodePtr left, right; Binary(std::string o, NodePtr l, NodePtr r):op(std::move(o)),left(std::move(l)),right(std::move(r)){} std::string json() const override; };
struct VarDecl final : Stmt { std::string type, name; NodePtr init; VarDecl(std::string t,std::string n,NodePtr i={}):type(std::move(t)),name(std::move(n)),init(std::move(i)){} std::string json() const override; };
struct Assign final : Stmt { std::string name; NodePtr value; Assign(std::string n,NodePtr v):name(std::move(n)),value(std::move(v)){} std::string json() const override; };
struct Return final : Stmt { NodePtr value; explicit Return(NodePtr v={}):value(std::move(v)){} std::string json() const override; };
struct ExprStmt final : Stmt { NodePtr value; explicit ExprStmt(NodePtr v):value(std::move(v)){} std::string json() const override; };
struct If final : Stmt { NodePtr condition, thenBranch, elseBranch; If(NodePtr c,NodePtr t,NodePtr e={}):condition(std::move(c)),thenBranch(std::move(t)),elseBranch(std::move(e)){} std::string json() const override; };
struct While final : Stmt { NodePtr condition, body; While(NodePtr c,NodePtr b):condition(std::move(c)),body(std::move(b)){} std::string json() const override; };
struct Block final : Stmt { std::vector<NodePtr> items; std::string json() const override; };
struct Function final : Node { std::string type,name; std::vector<std::pair<std::string,std::string>> params; std::shared_ptr<Block> body; std::string json() const override; };
struct Program final : Node { std::vector<NodePtr> items; std::string json() const override; };
std::string quote(const std::string&);
std::string to_dot(const Node&);
}
