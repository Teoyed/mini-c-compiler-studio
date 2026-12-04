%option noyywrap yylineno
%{
#include "parser.hpp"
#include "minic/driver.hpp"
#include <iostream>
#define YY_USER_ACTION yylloc->first_line=yylineno; yylloc->first_column=column_num; yylloc->last_line=yylineno; yylloc->last_column=column_num+yyleng; column_num += yyleng;
%}
DIG [0-9]
ID [A-Za-z_][A-Za-z0-9_]*
%%
[ \t\r]+                 ;
\n                       { column_num=1; }
"//"[^\n]*              ;
"int"                    return INT; "float"                  return FLOAT; "bool"                   return BOOL;
"if"                     return IF; "else"                   return ELSE; "while"                  return WHILE; "return"                 return RETURN;
"true"|"false"           { yylval->str=new std::string(yytext); return BOOL_LITERAL; }
{DIG}+\.{DIG}*|\.{DIG}+ { yylval->str=new std::string(yytext); return FLOAT_LITERAL; }
{DIG}+                   { yylval->str=new std::string(yytext); return INT_LITERAL; }
{ID}                     { yylval->str=new std::string(yytext); return IDENT; }
"=="                     return EQ; "<"                      return LT; ">"                      return GT;
"+"                      return PLUS; "-"                    return MINUS; "*"                    return STAR; "/"                    return SLASH;
"="                      return ASSIGN; ";"                    return SEMI; ","                    return COMMA;
"("                      return LPAREN; ")"                   return RPAREN; "{"                   return LBRACE; "}"                   return RBRACE;
.                        { std::cerr << "lexical error at " << yylineno << ':' << column_num-yyleng+1 << ": unexpected '" << yytext << "'\n"; return INVALID; }
%%
