%skeleton "lalr1.cc"
%require "3.0"
%defines
%define api.namespace {minic}
%define api.parser.class {Parser}
%define api.value.type variant
%define parse.error verbose
%locations
%code requires {
#include "minic/ast.hpp"
#include "minic/driver.hpp"
}
%code {
#include <iostream>
int yylex(minic::Parser::semantic_type*, minic::Parser::location_type*);
void minic::Parser::error(const location_type& l,const std::string& m){std::cerr<<"syntax error at "<<l.begin.line<<':'<<l.begin.column<<": "<<m<<'\n';}
}
%token INT FLOAT BOOL IF ELSE WHILE RETURN
%token <std::string*> IDENT INT_LITERAL FLOAT_LITERAL BOOL_LITERAL
%token EQ LT GT PLUS MINUS STAR SLASH ASSIGN SEMI COMMA LPAREN RPAREN LBRACE RBRACE INVALID
%type <std::string> type
%type <minic::NodePtr> external decl stmt expr primary
%type <std::shared_ptr<minic::Block>> block
%type <std::shared_ptr<minic::Function>> function
%type <std::vector<std::pair<std::string,std::string>>> params param_list
%left EQ LT GT
%left PLUS MINUS
%left STAR SLASH
%precedence UMINUS
%start program
%%
program: %empty { minic::root=std::make_shared<minic::Program>(); }
 | program external { minic::root->items.push_back($2); }
;
external: decl { $$=$1; } | function { $$=$1; };
type: INT {$$="int";}|FLOAT{$$="float";}|BOOL{$$="bool";};
decl: type IDENT SEMI {$$=std::make_shared<minic::VarDecl>($1,*$2);delete $2;}
 | type IDENT ASSIGN expr SEMI {$$=std::make_shared<minic::VarDecl>($1,*$2,$4);delete $2;};
function: type IDENT LPAREN RPAREN block {$$=std::make_shared<minic::Function>();$$->type=$1;$$->name=*$2;delete $2;$$->body=$5;}
 | type IDENT LPAREN param_list RPAREN block {$$=std::make_shared<minic::Function>();$$->type=$1;$$->name=*$2;delete $2;$$->params=$4;$$->body=$6;};
param_list: type IDENT {$$={{$1,*$2}};delete $2;}|param_list COMMA type IDENT {$1.push_back({$3,*$4});delete $4;$$=$1;};
block: LBRACE RBRACE {$$=std::make_shared<minic::Block>();}|LBRACE block_items RBRACE {$$=$2;};
block_items: stmt {auto b=std::make_shared<minic::Block>();b->items.push_back($1);$$=b;}|block_items stmt {$1->items.push_back($2);$$=$1;};
stmt: decl {$$=$1;}|block {$$=$1;}|IDENT ASSIGN expr SEMI {$$=std::make_shared<minic::Assign>(*$1,$3);delete $1;}|RETURN expr SEMI {$$=std::make_shared<minic::Return>($2);}|RETURN SEMI {$$=std::make_shared<minic::Return>();}|expr SEMI {$$=std::make_shared<minic::ExprStmt>($1);};
expr: expr PLUS expr {$$=std::make_shared<minic::Binary>("+",$1,$3);}|expr MINUS expr {$$=std::make_shared<minic::Binary>("-",$1,$3);}|expr STAR expr {$$=std::make_shared<minic::Binary>("*",$1,$3);}|expr SLASH expr {$$=std::make_shared<minic::Binary>("/",$1,$3);}|expr EQ expr {$$=std::make_shared<minic::Binary>("==",$1,$3);}|expr LT expr {$$=std::make_shared<minic::Binary>("<",$1,$3);}|expr GT expr {$$=std::make_shared<minic::Binary>(">",$1,$3);}|MINUS expr %prec UMINUS {$$=std::make_shared<minic::Binary>("unary-",std::make_shared<minic::Literal>("0"),$2);}|primary {$$=$1;};
primary: IDENT {$$=std::make_shared<minic::Identifier>(*$1);delete $1;}|INT_LITERAL {$$=std::make_shared<minic::Literal>(*$1);delete $1;}|FLOAT_LITERAL {$$=std::make_shared<minic::Literal>(*$1);delete $1;}|BOOL_LITERAL {$$=std::make_shared<minic::Literal>(*$1);delete $1;}|LPAREN expr RPAREN {$$=$2;};
%%
