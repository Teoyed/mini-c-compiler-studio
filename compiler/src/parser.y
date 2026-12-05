%{
#include "minic/ast.hpp"
#include "minic/driver.hpp"
#include <iostream>
#include <memory>
#include <string>
#include <cstring>
using namespace minic;
#define LOC(node, loc) do { (node)->line=(loc).first_line; (node)->column=(loc).first_column; } while(0)
int yylex(void);
void yyerror(const char* message);
int parse_line=1, parse_column=1;
%}
%union { char* str; minic::Node* node; minic::Block* block; minic::Function* function; std::vector<minic::NodePtr>* args; }
%locations
%token INT FLOAT BOOL IF ELSE WHILE RETURN INVALID
%token <str> IDENT INT_LITERAL FLOAT_LITERAL BOOL_LITERAL
%token EQ NE LT LE GT GE AND OR NOT PLUS MINUS STAR SLASH ASSIGN SEMI COMMA LPAREN RPAREN LBRACE RBRACE
%type <str> type
%type <node> external decl stmt expr primary
%type <block> block block_items function_body
%type <function> function
%type <str> params
%type <args> arguments
%left OR
%left AND
%left EQ NE
%left LT LE GT GE
%left PLUS MINUS
%left STAR SLASH
%right UMINUS UNOT
%nonassoc IF_WITHOUT_ELSE
%nonassoc ELSE
%start program
%%
program: /* empty */ { root=std::make_shared<Program>(); }
 | program external { root->items.emplace_back($2); }
;
external: decl { $$=$1; } | function { $$=$1; } | RETURN expr SEMI { $$=new Return(NodePtr($2)); } | RETURN SEMI { $$=new Return(); };
type: INT {$$=strdup("int");}|FLOAT{$$=strdup("float");}|BOOL{$$=strdup("bool");};
decl: type IDENT SEMI {$$=new VarDecl($1,$2);LOC($$,@2);}
 | type IDENT ASSIGN expr SEMI {$$=new VarDecl($1,$2,NodePtr($4));LOC($$,@2);};
function: type IDENT LPAREN RPAREN function_body {$$=new Function();$$->type=$1;$$->name=$2;$$->body=std::shared_ptr<Block>($5);LOC($$,@2);}
 | type IDENT LPAREN params RPAREN function_body {$$=new Function();$$->type=$1;$$->name=$2;$$->body=std::shared_ptr<Block>($6);std::string p($4);size_t start=0;while(start<p.size()){size_t mid=p.find(':',start),end=p.find(';',mid);$$->params.push_back({p.substr(start,mid-start),p.substr(mid+1,end-mid-1)});start=end+1;}LOC($$,@2);};
function_body: block {$$=$1;} | SEMI {$$=nullptr;};
params: type IDENT { $$=strdup((std::string($1)+":"+$2+";").c_str()); } | params COMMA type IDENT { $$=strdup((std::string($1)+$3+":"+$4+";").c_str()); };
block: LBRACE RBRACE {$$=new Block();}|LBRACE block_items RBRACE {$$=$2;};
block_items: stmt {$$=new Block();$$->items.emplace_back($1);}|block_items stmt {$1->items.emplace_back($2);$$=$1;};
stmt: decl {$$=$1;}|block {$$=$1;}|IDENT ASSIGN expr SEMI {$$=new Assign($1,NodePtr($3));LOC($$,@1);}|RETURN expr SEMI {$$=new Return(NodePtr($2));LOC($$,@1);}|RETURN SEMI {$$=new Return();LOC($$,@1);}|IF LPAREN expr RPAREN stmt %prec IF_WITHOUT_ELSE {$$=new If(NodePtr($3),NodePtr($5));LOC($$,@1);}|IF LPAREN expr RPAREN stmt ELSE stmt {$$=new If(NodePtr($3),NodePtr($5),NodePtr($7));LOC($$,@1);}|WHILE LPAREN expr RPAREN stmt {$$=new While(NodePtr($3),NodePtr($5));LOC($$,@1);}|expr SEMI {$$=new ExprStmt(NodePtr($1));};
expr: expr OR expr {$$=new Binary("||",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr AND expr {$$=new Binary("&&",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr PLUS expr {$$=new Binary("+",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr MINUS expr {$$=new Binary("-",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr STAR expr {$$=new Binary("*",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr SLASH expr {$$=new Binary("/",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr EQ expr {$$=new Binary("==",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr NE expr {$$=new Binary("!=",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr LT expr {$$=new Binary("<",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr LE expr {$$=new Binary("<=",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr GT expr {$$=new Binary(">",NodePtr($1),NodePtr($3));LOC($$,@2);}|expr GE expr {$$=new Binary(">=",NodePtr($1),NodePtr($3));LOC($$,@2);}|MINUS expr %prec UMINUS {$$=new Binary("unary-",NodePtr(new Literal("0")),NodePtr($2));LOC($$,@1);}|NOT expr %prec UNOT {$$=new Binary("unary!",NodePtr(new Literal("true")),NodePtr($2));LOC($$,@1);}|primary {$$=$1;};
primary: IDENT {$$=new Identifier($1);LOC($$,@1);} | IDENT LPAREN RPAREN {$$=new Call($1);LOC($$,@1);} | IDENT LPAREN arguments RPAREN {auto c=new Call($1);for(auto& a:*$3)c->args.push_back(a);delete $3;$$=c;LOC($$,@1);} | INT_LITERAL {$$=new Literal($1);LOC($$,@1);} | FLOAT_LITERAL {$$=new Literal($1);LOC($$,@1);} | BOOL_LITERAL {$$=new Literal($1);LOC($$,@1);} | LPAREN expr RPAREN {$$=$2;};
arguments: expr { $$=new std::vector<NodePtr>();$$->push_back(NodePtr($1)); } | arguments COMMA expr {$1->push_back(NodePtr($3));$$=$1;};
%%
void yyerror(const char* message) { std::cerr << "syntax error at " << parse_line << ':' << parse_column << ": " << message << '\n'; }
