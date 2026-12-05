%option noyywrap yylineno
%{
#include "minic/ast.hpp"
#include "minic/driver.hpp"
#include "parser.hpp"
#include <cstring>
#include <iostream>
#define YY_USER_ACTION { yylloc_line=minic::line_num; yylloc_col=minic::column_num; yylloc.first_line=yylloc.last_line=yylloc_line; yylloc.first_column=yylloc_col; yylloc.last_column=yylloc_col+yyleng-1; minic::column_num += yyleng; }
static int yylloc_line=1, yylloc_col=1;
extern int parse_line, parse_column;
#define TOK(tok, label) { minic::tokens.push_back({label, yytext, yylloc_line, yylloc_col}); parse_line=yylloc_line; parse_column=yylloc_col; return tok; }
%}
DIG [0-9]
ID [A-Za-z_][A-Za-z0-9_]*
%%
[ \t\r]+                 ;
\n                       { minic::line_num++; minic::column_num=1; }
"//"[^\n]*              ;
"int"                    TOK(INT,"INT")
"float"                  TOK(FLOAT,"FLOAT")
"bool"                   TOK(BOOL,"BOOL")
"if"                     TOK(IF,"IF")
"else"                   TOK(ELSE,"ELSE")
"while"                  TOK(WHILE,"WHILE")
"return"                 TOK(RETURN,"RETURN")
"true"|"false"           { yylval.str=strdup(yytext); TOK(BOOL_LITERAL,"BOOL_LITERAL") }
{DIG}+\.{DIG}*|\.{DIG}+ { yylval.str=strdup(yytext); TOK(FLOAT_LITERAL,"NUMBER") }
{DIG}+                   { yylval.str=strdup(yytext); TOK(INT_LITERAL,"NUMBER") }
{ID}                     { yylval.str=strdup(yytext); TOK(IDENT,"IDENT") }
"=="                     TOK(EQ,"EQ")
"!="                     TOK(NE,"NE")
"&&"                     TOK(AND,"AND")
"||"                     TOK(OR,"OR")
"<="                     TOK(LE,"LE")
">="                     TOK(GE,"GE")
"!"                      TOK(NOT,"NOT")
"<"                      TOK(LT,"LT")
">"                      TOK(GT,"GT")
"+"                      TOK(PLUS,"PLUS")
"-"                      TOK(MINUS,"MINUS")
"*"                      TOK(STAR,"STAR")
"/"                      TOK(SLASH,"SLASH")
"="                      TOK(ASSIGN,"ASSIGN")
";"                      TOK(SEMI,"SEMI")
","                      TOK(COMMA,"COMMA")
"("                      TOK(LPAREN,"LPAREN")
")"                      TOK(RPAREN,"RPAREN")
"{"                      TOK(LBRACE,"LBRACE")
"}"                      TOK(RBRACE,"RBRACE")
.                        { std::cerr << "lexical error at " << yylloc_line << ':' << yylloc_col << ": unexpected '" << yytext << "'\n"; return INVALID; }
%%
