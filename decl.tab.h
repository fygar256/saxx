/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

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

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_YY_DECL_TAB_H_INCLUDED
# define YY_YY_DECL_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    NL = 258,                      /* NL  */
    SEP = 259,                     /* SEP  */
    GOTO = 260,                    /* GOTO  */
    UNLESS = 261,                  /* UNLESS  */
    A_IF = 262,                    /* A_IF  */
    ASSIGN = 263,                  /* ASSIGN  */
    K_COMMENT = 264,               /* K_COMMENT  */
    K_OP = 265,                    /* K_OP  */
    K_BLOCK = 266,                 /* K_BLOCK  */
    K_ENDBLOCK = 267,              /* K_ENDBLOCK  */
    K_PREFIX = 268,                /* K_PREFIX  */
    K_SCRATCH = 269,               /* K_SCRATCH  */
    K_LABEL = 270,                 /* K_LABEL  */
    K_IF = 271,                    /* K_IF  */
    K_TYPE = 272,                  /* K_TYPE  */
    K_ACCESS = 273,                /* K_ACCESS  */
    K_WIDTH = 274,                 /* K_WIDTH  */
    K_IMM = 275,                   /* K_IMM  */
    K_TEMP = 276,                  /* K_TEMP  */
    K_SAVED = 277,                 /* K_SAVED  */
    K_ARGS = 278,                  /* K_ARGS  */
    K_STACKARGS = 279,             /* K_STACKARGS  */
    K_RESULT = 280,                /* K_RESULT  */
    K_FRAME = 281,                 /* K_FRAME  */
    K_WORD = 282,                  /* K_WORD  */
    K_ALIGN = 283,                 /* K_ALIGN  */
    K_REG = 284,                   /* K_REG  */
    K_CALL = 285,                  /* K_CALL  */
    ROLE = 286,                    /* ROLE  */
    K_ONE = 287,                   /* K_ONE  */
    K_SET = 288,                   /* K_SET  */
    K_ARITH = 289,                 /* K_ARITH  */
    ID = 290,                      /* ID  */
    NUM = 291,                     /* NUM  */
    STR = 292,                     /* STR  */
    PATTERN = 293,                 /* PATTERN  */
    CONDGOTO = 294                 /* CONDGOTO  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 24 "decl.y"
 char *str; int num; Action *act; LabelRef lab; StrList *list; RuleOpnd ro; 

#line 106 "decl.tab.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;


int yyparse (void);


#endif /* !YY_YY_DECL_TAB_H_INCLUDED  */
