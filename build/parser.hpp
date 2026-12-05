/* A Bison parser, made by GNU Bison 2.3.  */

/* Skeleton interface for Bison's Yacc-like parsers in C

   Copyright (C) 1984, 1989, 1990, 2000, 2001, 2002, 2003, 2004, 2005, 2006
   Free Software Foundation, Inc.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 51 Franklin Street, Fifth Floor,
   Boston, MA 02110-1301, USA.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* Tokens.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
   /* Put the tokens into the symbol table, so that GDB and other debuggers
      know about them.  */
   enum yytokentype {
     INT = 258,
     FLOAT = 259,
     BOOL = 260,
     IF = 261,
     ELSE = 262,
     WHILE = 263,
     RETURN = 264,
     INVALID = 265,
     IDENT = 266,
     INT_LITERAL = 267,
     FLOAT_LITERAL = 268,
     BOOL_LITERAL = 269,
     EQ = 270,
     NE = 271,
     LT = 272,
     LE = 273,
     GT = 274,
     GE = 275,
     AND = 276,
     OR = 277,
     NOT = 278,
     PLUS = 279,
     MINUS = 280,
     STAR = 281,
     SLASH = 282,
     ASSIGN = 283,
     SEMI = 284,
     COMMA = 285,
     LPAREN = 286,
     RPAREN = 287,
     LBRACE = 288,
     RBRACE = 289,
     UNOT = 290,
     UMINUS = 291,
     IF_WITHOUT_ELSE = 292
   };
#endif
/* Tokens.  */
#define INT 258
#define FLOAT 259
#define BOOL 260
#define IF 261
#define ELSE 262
#define WHILE 263
#define RETURN 264
#define INVALID 265
#define IDENT 266
#define INT_LITERAL 267
#define FLOAT_LITERAL 268
#define BOOL_LITERAL 269
#define EQ 270
#define NE 271
#define LT 272
#define LE 273
#define GT 274
#define GE 275
#define AND 276
#define OR 277
#define NOT 278
#define PLUS 279
#define MINUS 280
#define STAR 281
#define SLASH 282
#define ASSIGN 283
#define SEMI 284
#define COMMA 285
#define LPAREN 286
#define RPAREN 287
#define LBRACE 288
#define RBRACE 289
#define UNOT 290
#define UMINUS 291
#define IF_WITHOUT_ELSE 292




#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
#line 14 "compiler/src/parser.y"
{ char* str; minic::Node* node; minic::Block* block; minic::Function* function; std::vector<minic::NodePtr>* args; }
/* Line 1529 of yacc.c.  */
#line 125 "build/parser.hpp"
	YYSTYPE;
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
# define YYSTYPE_IS_TRIVIAL 1
#endif

extern YYSTYPE yylval;

#if ! defined YYLTYPE && ! defined YYLTYPE_IS_DECLARED
typedef struct YYLTYPE
{
  int first_line;
  int first_column;
  int last_line;
  int last_column;
} YYLTYPE;
# define yyltype YYLTYPE /* obsolescent; will be withdrawn */
# define YYLTYPE_IS_DECLARED 1
# define YYLTYPE_IS_TRIVIAL 1
#endif

extern YYLTYPE yylloc;
