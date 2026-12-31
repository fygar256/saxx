/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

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

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "decl.y"

/* decl.y -- 構文ファイルとターゲットファイルの文法（yacc） */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "saxx.h"
int yylex(void);
static void yyerror(const char *s){ decl_error(decl_line, "%s", s); }
static Action *mk(int kind){ Action *a = xalloc(sizeof *a); a->kind = kind; return a; }
static Action *chain(Action *l, Action *a){
    Action *p = l;
    if(!l) return a;
    while(p->next) p = p->next;
    p->next = a;
    return l;
}
static RuleOpnd ropnd(int kind, char *s){
    RuleOpnd o; o.kind = kind; o.name = s; o.num = kind == RO_NUM ? strtoll(s, NULL, 0) : 0;
    o.lo = LLONG_MIN; o.hi = LLONG_MAX;
    return o;
}

#line 95 "decl.tab.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "decl.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_NL = 3,                         /* NL  */
  YYSYMBOL_SEP = 4,                        /* SEP  */
  YYSYMBOL_GOTO = 5,                       /* GOTO  */
  YYSYMBOL_UNLESS = 6,                     /* UNLESS  */
  YYSYMBOL_A_IF = 7,                       /* A_IF  */
  YYSYMBOL_ASSIGN = 8,                     /* ASSIGN  */
  YYSYMBOL_K_COMMENT = 9,                  /* K_COMMENT  */
  YYSYMBOL_K_OP = 10,                      /* K_OP  */
  YYSYMBOL_K_BLOCK = 11,                   /* K_BLOCK  */
  YYSYMBOL_K_ENDBLOCK = 12,                /* K_ENDBLOCK  */
  YYSYMBOL_K_PREFIX = 13,                  /* K_PREFIX  */
  YYSYMBOL_K_SCRATCH = 14,                 /* K_SCRATCH  */
  YYSYMBOL_K_LABEL = 15,                   /* K_LABEL  */
  YYSYMBOL_K_IF = 16,                      /* K_IF  */
  YYSYMBOL_K_TYPE = 17,                    /* K_TYPE  */
  YYSYMBOL_K_ACCESS = 18,                  /* K_ACCESS  */
  YYSYMBOL_K_WIDTH = 19,                   /* K_WIDTH  */
  YYSYMBOL_K_IMM = 20,                     /* K_IMM  */
  YYSYMBOL_K_TEMP = 21,                    /* K_TEMP  */
  YYSYMBOL_K_SAVED = 22,                   /* K_SAVED  */
  YYSYMBOL_K_ARGS = 23,                    /* K_ARGS  */
  YYSYMBOL_K_STACKARGS = 24,               /* K_STACKARGS  */
  YYSYMBOL_K_RESULT = 25,                  /* K_RESULT  */
  YYSYMBOL_K_FRAME = 26,                   /* K_FRAME  */
  YYSYMBOL_K_WORD = 27,                    /* K_WORD  */
  YYSYMBOL_K_ALIGN = 28,                   /* K_ALIGN  */
  YYSYMBOL_K_REG = 29,                     /* K_REG  */
  YYSYMBOL_K_CALL = 30,                    /* K_CALL  */
  YYSYMBOL_ROLE = 31,                      /* ROLE  */
  YYSYMBOL_K_ONE = 32,                     /* K_ONE  */
  YYSYMBOL_K_SET = 33,                     /* K_SET  */
  YYSYMBOL_K_ARITH = 34,                   /* K_ARITH  */
  YYSYMBOL_ID = 35,                        /* ID  */
  YYSYMBOL_NUM = 36,                       /* NUM  */
  YYSYMBOL_STR = 37,                       /* STR  */
  YYSYMBOL_PATTERN = 38,                   /* PATTERN  */
  YYSYMBOL_CONDGOTO = 39,                  /* CONDGOTO  */
  YYSYMBOL_40_ = 40,                       /* ':'  */
  YYSYMBOL_41_ = 41,                       /* '.'  */
  YYSYMBOL_42_ = 42,                       /* ';'  */
  YYSYMBOL_43_ = 43,                       /* '+'  */
  YYSYMBOL_44_ = 44,                       /* '-'  */
  YYSYMBOL_45_ = 45,                       /* '$'  */
  YYSYMBOL_46_ = 46,                       /* ','  */
  YYSYMBOL_47_ = 47,                       /* '#'  */
  YYSYMBOL_48_ = 48,                       /* '['  */
  YYSYMBOL_49_ = 49,                       /* ']'  */
  YYSYMBOL_YYACCEPT = 50,                  /* $accept  */
  YYSYMBOL_file = 51,                      /* file  */
  YYSYMBOL_line = 52,                      /* line  */
  YYSYMBOL_directive = 53,                 /* directive  */
  YYSYMBOL_ids = 54,                       /* ids  */
  YYSYMBOL_nums = 55,                      /* nums  */
  YYSYMBOL_quals = 56,                     /* quals  */
  YYSYMBOL_actions = 57,                   /* actions  */
  YYSYMBOL_action = 58,                    /* action  */
  YYSYMBOL_lref = 59,                      /* lref  */
  YYSYMBOL_opnd = 60,                      /* opnd  */
  YYSYMBOL_rule = 61,                      /* rule  */
  YYSYMBOL_strs = 62,                      /* strs  */
  YYSYMBOL_ro = 63                         /* ro  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_uint8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if 1

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* 1 */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  2
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   140

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  50
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  14
/* YYNRULES -- Number of rules.  */
#define YYNRULES  65
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  150

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   294


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,    47,    45,     2,     2,     2,
       2,     2,     2,    43,    46,    44,    41,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,    40,    42,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,    48,     2,    49,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int8 yyrline[] =
{
       0,    38,    38,    38,    39,    40,    41,    42,    43,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      68,    69,    71,    72,    74,    75,    78,    79,    80,    83,
      84,    85,    86,    87,    88,    89,    90,    92,    93,    94,
      96,    96,    97,    98,    99,   100,   101,   103,   105,   108,
     109,   111,   112,   113,   115,   116
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "NL", "SEP", "GOTO",
  "UNLESS", "A_IF", "ASSIGN", "K_COMMENT", "K_OP", "K_BLOCK", "K_ENDBLOCK",
  "K_PREFIX", "K_SCRATCH", "K_LABEL", "K_IF", "K_TYPE", "K_ACCESS",
  "K_WIDTH", "K_IMM", "K_TEMP", "K_SAVED", "K_ARGS", "K_STACKARGS",
  "K_RESULT", "K_FRAME", "K_WORD", "K_ALIGN", "K_REG", "K_CALL", "ROLE",
  "K_ONE", "K_SET", "K_ARITH", "ID", "NUM", "STR", "PATTERN", "CONDGOTO",
  "':'", "'.'", "';'", "'+'", "'-'", "'$'", "','", "'#'", "'['", "']'",
  "$accept", "file", "line", "directive", "ids", "nums", "quals",
  "actions", "action", "lref", "opnd", "rule", "strs", "ro", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-92)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     -92,    81,   -92,     9,   -92,    -3,   -10,   -16,     7,   -92,
      10,   -92,    11,    13,    15,    16,   -92,    17,   -92,   -92,
     -92,    19,    21,    22,    23,    25,   -92,    27,    -4,   -92,
     -92,   -14,   -92,    48,    55,   -92,    59,   -92,    29,   -92,
     -92,    32,    64,   -14,    33,    31,    37,    40,    32,    32,
      32,    41,   -92,    42,   -92,   -92,    -9,    75,     2,   -22,
     -22,   -92,   -92,   -92,    45,    39,   -92,   -92,    46,    50,
      32,   -92,    46,    70,    53,   -92,   -92,   -92,    82,   -92,
     -92,    46,   -17,    79,    80,    -2,    -1,   -92,    85,   117,
      76,    77,   -14,   -92,    86,   -92,    86,   -14,   -92,    32,
      89,    32,    86,    87,    91,   -92,   -17,   -17,    -6,   -92,
      32,   -92,     2,   -92,    46,   -14,    93,    84,   -92,   122,
     -92,    96,   -92,   -92,   -92,   -92,   -92,    -8,   -92,    86,
     128,    94,   -14,    98,   -92,    -6,    -6,    46,    99,   132,
     133,   -92,   -92,    86,    90,    46,    46,   -92,    86,    86
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       2,     0,     1,     0,     4,     0,     0,     0,     0,    12,
       0,    30,     0,     0,     0,     0,    32,     0,    30,    30,
      30,     0,     0,     0,     0,     0,    30,     0,     0,    34,
      34,     0,     3,     0,     0,     8,     0,     9,     0,    30,
      13,    14,     0,     0,     0,     0,    26,     0,    15,    16,
      17,     0,    20,     0,    22,    23,    28,     0,    36,     0,
       0,    61,    64,    65,     0,     0,     5,     7,     0,     0,
      11,    31,     0,     0,     0,    30,    33,    27,     0,    21,
      30,     0,     0,     0,     0,    30,     0,    37,     0,     0,
       0,    62,     0,    59,    53,    10,    52,     0,    24,    25,
      18,    29,    54,    47,     0,    41,     0,     0,     0,    39,
      40,     6,     0,    35,     0,     0,     0,     0,    60,     0,
      19,     0,    49,    43,    42,    50,    51,    44,    38,    55,
       0,     0,     0,     0,    48,     0,     0,     0,     0,     0,
       0,    45,    46,    57,     0,     0,     0,    63,    58,    56
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -92,   -92,   -92,   -92,   -15,   -92,   108,   -92,    28,   -67,
     -91,   -92,   -71,   -43
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int8 yydefgoto[] =
{
       0,     1,    32,    33,    41,    46,    59,    86,    87,   105,
     127,    34,    94,    65
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_uint8 yytable[] =
{
      73,    96,   111,    48,    49,    50,   108,    82,    83,    84,
     102,    56,    35,    61,    62,    63,    89,    90,   103,    88,
      38,    61,    62,    63,    70,    64,    71,    37,   104,   125,
     126,    80,    36,    64,    58,   135,   136,    85,   109,   123,
     124,   112,    39,   129,   141,   142,    42,    40,    43,   117,
      44,    66,    45,    47,   119,    51,    52,    53,    67,    54,
      99,    55,    57,    68,    69,   101,   143,    71,    72,    74,
     110,    75,   130,    76,   148,   149,    77,    78,    79,    81,
      91,     2,     3,    93,     4,    92,     5,    95,    98,   139,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    97,   100,   106,   107,
     113,   114,   115,   118,   120,   116,   122,   133,   121,   131,
     132,   134,   137,   140,   138,   144,   145,   146,    60,   147,
     128
};

static const yytype_uint8 yycheck[] =
{
      43,    72,     3,    18,    19,    20,     8,     5,     6,     7,
      81,    26,     3,    35,    36,    37,    59,    60,    35,    41,
      36,    35,    36,    37,    39,    47,    35,    37,    45,    35,
      36,    40,    35,    47,    38,    43,    44,    35,    40,   106,
     107,    42,    35,   114,   135,   136,    35,    37,    35,    92,
      35,     3,    36,    36,    97,    36,    35,    35,     3,    36,
      75,    36,    35,     4,    35,    80,   137,    35,     4,    36,
      85,    40,   115,    36,   145,   146,    36,    36,    36,     4,
      35,     0,     1,    37,     3,    46,     5,    37,    35,   132,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    46,    35,    39,    39,
      35,     4,    46,    37,    35,    48,    35,     5,    41,    36,
      46,    35,     4,    35,    40,    36,     4,     4,    30,    49,
     112
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,    51,     0,     1,     3,     5,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    52,    53,    61,     3,    35,    37,    36,    35,
      37,    54,    35,    35,    35,    36,    55,    36,    54,    54,
      54,    36,    35,    35,    36,    36,    54,    35,    38,    56,
      56,    35,    36,    37,    47,    63,     3,     3,     4,    35,
      54,    35,     4,    63,    36,    40,    36,    36,    36,    36,
      40,     4,     5,     6,     7,    35,    57,    58,    41,    63,
      63,    35,    46,    37,    62,    37,    62,    46,    35,    54,
      35,    54,    62,    35,    45,    59,    39,    39,     8,    40,
      54,     3,    42,    35,     4,    46,    48,    63,    37,    63,
      35,    41,    35,    59,    59,    35,    36,    60,    58,    62,
      63,    36,    46,     5,    35,    43,    44,     4,    40,    63,
      35,    60,    60,    62,    36,     4,     4,    49,    62,    62
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    50,    51,    51,    52,    52,    52,    52,    52,    53,
      53,    53,    53,    53,    53,    53,    53,    53,    53,    53,
      53,    53,    53,    53,    53,    53,    53,    53,    53,    53,
      54,    54,    55,    55,    56,    56,    57,    57,    57,    58,
      58,    58,    58,    58,    58,    58,    58,    59,    59,    59,
      60,    60,    61,    61,    61,    61,    61,    61,    61,    62,
      62,    63,    63,    63,    63,    63
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     2,     1,     2,     4,     2,     2,     2,
       4,     3,     1,     2,     2,     2,     2,     2,     4,     5,
       2,     3,     2,     2,     4,     4,     2,     3,     2,     4,
       0,     2,     0,     2,     0,     3,     0,     1,     3,     2,
       2,     2,     3,     3,     3,     5,     5,     1,     3,     2,
       1,     1,     4,     4,     4,     5,     9,     7,     8,     1,
       2,     1,     2,     7,     1,     1
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




#ifndef yystrlen
# if defined __GLIBC__ && defined _STRING_H
#  define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
# else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
# endif
#endif

#ifndef yystpcpy
# if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#  define yystpcpy stpcpy
# else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
static char *
yystpcpy (char *yydest, const char *yysrc)
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
# endif
#endif

#ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYPTRDIFF_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYPTRDIFF_T yyn = 0;
      char const *yyp = yystr;
      for (;;)
        switch (*++yyp)
          {
          case '\'':
          case ',':
            goto do_not_strip_quotes;

          case '\\':
            if (*++yyp != '\\')
              goto do_not_strip_quotes;
            else
              goto append;

          append:
          default:
            if (yyres)
              yyres[yyn] = *yyp;
            yyn++;
            break;

          case '"':
            if (yyres)
              yyres[yyn] = '\0';
            return yyn;
          }
    do_not_strip_quotes: ;
    }

  if (yyres)
    return yystpcpy (yyres, yystr) - yyres;
  else
    return yystrlen (yystr);
}
#endif


static int
yy_syntax_error_arguments (const yypcontext_t *yyctx,
                           yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  /* There are many possibilities here to consider:
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yyctx->yytoken != YYSYMBOL_YYEMPTY)
    {
      int yyn;
      if (yyarg)
        yyarg[yycount] = yyctx->yytoken;
      ++yycount;
      yyn = yypcontext_expected_tokens (yyctx,
                                        yyarg ? yyarg + 1 : yyarg, yyargn - 1);
      if (yyn == YYENOMEM)
        return YYENOMEM;
      else
        yycount += yyn;
    }
  return yycount;
}

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return -1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return YYENOMEM if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                const yypcontext_t *yyctx)
{
  enum { YYARGS_MAX = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  yysymbol_kind_t yyarg[YYARGS_MAX];
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

  /* Actual size of YYARG. */
  int yycount = yy_syntax_error_arguments (yyctx, yyarg, YYARGS_MAX);
  if (yycount == YYENOMEM)
    return YYENOMEM;

  switch (yycount)
    {
#define YYCASE_(N, S)                       \
      case N:                               \
        yyformat = S;                       \
        break
    default: /* Avoid compiler warnings. */
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
    }

  /* Compute error message size.  Don't count the "%s"s, but reserve
     room for the terminator.  */
  yysize = yystrlen (yyformat) - 2 * yycount + 1;
  {
    int yyi;
    for (yyi = 0; yyi < yycount; ++yyi)
      {
        YYPTRDIFF_T yysize1
          = yysize + yytnamerr (YY_NULLPTR, yytname[yyarg[yyi]]);
        if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
          yysize = yysize1;
        else
          return YYENOMEM;
      }
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return -1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp += yytnamerr (yyp, yytname[yyarg[yyi++]]);
          yyformat += 2;
        }
      else
        {
          ++yyp;
          ++yyformat;
        }
  }
  return 0;
}


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 6: /* line: ROLE PATTERN actions NL  */
#line 41 "decl.y"
                                    { add_clause((yyvsp[-3].num), (yyvsp[-2].str), (yyvsp[-1].act), decl_line - 1); }
#line 1502 "decl.tab.c"
    break;

  case 8: /* line: error NL  */
#line 43 "decl.y"
                                    { yyerrok; }
#line 1508 "decl.tab.c"
    break;

  case 9: /* directive: K_COMMENT STR  */
#line 46 "decl.y"
                                    { set_comment((yyvsp[0].str)); }
#line 1514 "decl.tab.c"
    break;

  case 10: /* directive: K_OP NUM ID STR  */
#line 47 "decl.y"
                                    { add_op(atoi((yyvsp[-2].str)), (yyvsp[-1].str), (yyvsp[0].str)); }
#line 1520 "decl.tab.c"
    break;

  case 11: /* directive: K_BLOCK ID ids  */
#line 48 "decl.y"
                                    { begin_block((yyvsp[-1].str), (yyvsp[0].list)); }
#line 1526 "decl.tab.c"
    break;

  case 12: /* directive: K_ENDBLOCK  */
#line 49 "decl.y"
                                    { end_block(); }
#line 1532 "decl.tab.c"
    break;

  case 13: /* directive: K_PREFIX STR  */
#line 50 "decl.y"
                                    { set_prefix((yyvsp[0].str)); }
#line 1538 "decl.tab.c"
    break;

  case 14: /* directive: K_SCRATCH ids  */
#line 51 "decl.y"
                                    { set_scratch((yyvsp[0].list)); }
#line 1544 "decl.tab.c"
    break;

  case 15: /* directive: K_TEMP ids  */
#line 52 "decl.y"
                                    { set_temp((yyvsp[0].list)); }
#line 1550 "decl.tab.c"
    break;

  case 16: /* directive: K_SAVED ids  */
#line 53 "decl.y"
                                    { set_saved((yyvsp[0].list)); }
#line 1556 "decl.tab.c"
    break;

  case 17: /* directive: K_ARGS ids  */
#line 54 "decl.y"
                                    { set_args((yyvsp[0].list)); }
#line 1562 "decl.tab.c"
    break;

  case 18: /* directive: K_STACKARGS NUM NUM ID  */
#line 55 "decl.y"
                                    { set_stackargs((yyvsp[-2].str), (yyvsp[-1].str), (yyvsp[0].str), NULL); }
#line 1568 "decl.tab.c"
    break;

  case 19: /* directive: K_STACKARGS NUM NUM ID ID  */
#line 56 "decl.y"
                                    { set_stackargs((yyvsp[-3].str), (yyvsp[-2].str), (yyvsp[-1].str), (yyvsp[0].str)); }
#line 1574 "decl.tab.c"
    break;

  case 20: /* directive: K_RESULT ID  */
#line 57 "decl.y"
                                    { set_result((yyvsp[0].str)); }
#line 1580 "decl.tab.c"
    break;

  case 21: /* directive: K_FRAME ID NUM  */
#line 58 "decl.y"
                                    { set_frame((yyvsp[-1].str), (yyvsp[0].str)); }
#line 1586 "decl.tab.c"
    break;

  case 22: /* directive: K_WORD NUM  */
#line 59 "decl.y"
                                    { set_word((yyvsp[0].str)); }
#line 1592 "decl.tab.c"
    break;

  case 23: /* directive: K_ALIGN NUM  */
#line 60 "decl.y"
                                    { set_align((yyvsp[0].str)); }
#line 1598 "decl.tab.c"
    break;

  case 24: /* directive: K_TYPE ID NUM ID  */
#line 61 "decl.y"
                                    { add_type((yyvsp[-2].str), (yyvsp[-1].str), (yyvsp[0].str)); }
#line 1604 "decl.tab.c"
    break;

  case 25: /* directive: K_ACCESS NUM ':' ids  */
#line 62 "decl.y"
                                    { add_access((yyvsp[-2].str), (yyvsp[0].list)); }
#line 1610 "decl.tab.c"
    break;

  case 26: /* directive: K_WIDTH nums  */
#line 63 "decl.y"
                                    { set_width((yyvsp[0].list)); }
#line 1616 "decl.tab.c"
    break;

  case 27: /* directive: K_IMM NUM NUM  */
#line 64 "decl.y"
                                    { set_imm((yyvsp[-1].str), (yyvsp[0].str)); }
#line 1622 "decl.tab.c"
    break;

  case 28: /* directive: K_REG ids  */
#line 65 "decl.y"
                                    { add_reg((yyvsp[0].list), NULL); }
#line 1628 "decl.tab.c"
    break;

  case 29: /* directive: K_REG ids ':' ids  */
#line 66 "decl.y"
                                    { add_reg((yyvsp[-2].list), (yyvsp[0].list)); }
#line 1634 "decl.tab.c"
    break;

  case 30: /* ids: %empty  */
#line 68 "decl.y"
                                    { (yyval.list) = NULL; }
#line 1640 "decl.tab.c"
    break;

  case 31: /* ids: ids ID  */
#line 69 "decl.y"
                                    { (yyval.list) = str_append((yyvsp[-1].list), (yyvsp[0].str)); }
#line 1646 "decl.tab.c"
    break;

  case 32: /* nums: %empty  */
#line 71 "decl.y"
                                    { (yyval.list) = NULL; }
#line 1652 "decl.tab.c"
    break;

  case 33: /* nums: nums NUM  */
#line 72 "decl.y"
                                    { (yyval.list) = str_append((yyvsp[-1].list), (yyvsp[0].str)); }
#line 1658 "decl.tab.c"
    break;

  case 34: /* quals: %empty  */
#line 74 "decl.y"
                                    { (yyval.list) = NULL; }
#line 1664 "decl.tab.c"
    break;

  case 35: /* quals: quals '.' ID  */
#line 75 "decl.y"
                                    { (yyval.list) = str_append((yyvsp[-2].list), (yyvsp[0].str)); }
#line 1670 "decl.tab.c"
    break;

  case 36: /* actions: %empty  */
#line 78 "decl.y"
                                    { (yyval.act) = NULL; }
#line 1676 "decl.tab.c"
    break;

  case 37: /* actions: action  */
#line 79 "decl.y"
                                    { (yyval.act) = (yyvsp[0].act); }
#line 1682 "decl.tab.c"
    break;

  case 38: /* actions: actions ';' action  */
#line 80 "decl.y"
                                    { (yyval.act) = chain((yyvsp[-2].act), (yyvsp[0].act)); }
#line 1688 "decl.tab.c"
    break;

  case 39: /* action: ID ':'  */
#line 83 "decl.y"
                                    { (yyval.act) = mk(ACT_LABEL); (yyval.act)->lab.name = (yyvsp[-1].str); }
#line 1694 "decl.tab.c"
    break;

  case 40: /* action: ID ids  */
#line 84 "decl.y"
                                    { (yyval.act) = named_action((yyvsp[-1].str), (yyvsp[0].list)); }
#line 1700 "decl.tab.c"
    break;

  case 41: /* action: GOTO lref  */
#line 85 "decl.y"
                                    { (yyval.act) = mk(ACT_GOTO); (yyval.act)->lab = (yyvsp[0].lab); }
#line 1706 "decl.tab.c"
    break;

  case 42: /* action: A_IF CONDGOTO lref  */
#line 86 "decl.y"
                                    { (yyval.act) = mk(ACT_IF); (yyval.act)->cond = (yyvsp[-1].str); (yyval.act)->lab = (yyvsp[0].lab); }
#line 1712 "decl.tab.c"
    break;

  case 43: /* action: UNLESS CONDGOTO lref  */
#line 87 "decl.y"
                                    { (yyval.act) = mk(ACT_UNLESS); (yyval.act)->cond = (yyvsp[-1].str); (yyval.act)->lab = (yyvsp[0].lab); }
#line 1718 "decl.tab.c"
    break;

  case 44: /* action: ID ASSIGN opnd  */
#line 88 "decl.y"
                                    { (yyval.act) = mk(ACT_SET); (yyval.act)->x = (yyvsp[-2].str); (yyval.act)->y = (yyvsp[0].str); }
#line 1724 "decl.tab.c"
    break;

  case 45: /* action: ID ASSIGN opnd '+' opnd  */
#line 89 "decl.y"
                                    { (yyval.act) = mk(ACT_ADD); (yyval.act)->x = (yyvsp[-4].str); (yyval.act)->y = (yyvsp[-2].str); (yyval.act)->z = (yyvsp[0].str); }
#line 1730 "decl.tab.c"
    break;

  case 46: /* action: ID ASSIGN opnd '-' opnd  */
#line 90 "decl.y"
                                    { (yyval.act) = mk(ACT_SUB); (yyval.act)->x = (yyvsp[-4].str); (yyval.act)->y = (yyvsp[-2].str); (yyval.act)->z = (yyvsp[0].str); }
#line 1736 "decl.tab.c"
    break;

  case 47: /* lref: ID  */
#line 92 "decl.y"
                                    { (yyval.lab).tag = NULL; (yyval.lab).name = (yyvsp[0].str); }
#line 1742 "decl.tab.c"
    break;

  case 48: /* lref: ID '.' ID  */
#line 93 "decl.y"
                                    { (yyval.lab).tag = (yyvsp[-2].str); (yyval.lab).name = (yyvsp[0].str); }
#line 1748 "decl.tab.c"
    break;

  case 49: /* lref: '$' ID  */
#line 94 "decl.y"
                                    { (yyval.lab).tag = "$"; (yyval.lab).name = (yyvsp[0].str); }
#line 1754 "decl.tab.c"
    break;

  case 52: /* rule: K_LABEL ID SEP strs  */
#line 97 "decl.y"
                                    { add_rule(RU_LABEL, NULL, 0, NULL, (yyvsp[-2].str), (yyvsp[0].list)); }
#line 1760 "decl.tab.c"
    break;

  case 53: /* rule: GOTO ID SEP strs  */
#line 98 "decl.y"
                                    { add_rule(RU_GOTO, NULL, 0, NULL, (yyvsp[-2].str), (yyvsp[0].list)); }
#line 1766 "decl.tab.c"
    break;

  case 54: /* rule: K_CALL ID SEP strs  */
#line 99 "decl.y"
                                    { add_rule(RU_CALL, NULL, 0, NULL, (yyvsp[-2].str), (yyvsp[0].list)); }
#line 1772 "decl.tab.c"
    break;

  case 55: /* rule: K_ONE quals ro SEP strs  */
#line 100 "decl.y"
                                    { RuleOpnd o[1]; o[0] = (yyvsp[-2].ro); add_rule((yyvsp[-4].num), NULL, 1, o, NULL, (yyvsp[0].list)); rule_types((yyvsp[-3].list)); }
#line 1778 "decl.tab.c"
    break;

  case 56: /* rule: K_IF ID ro ',' ro GOTO ID SEP strs  */
#line 102 "decl.y"
                                    { RuleOpnd o[2]; o[0] = (yyvsp[-6].ro); o[1] = (yyvsp[-4].ro); add_rule(RU_IF, (yyvsp[-7].str), 2, o, (yyvsp[-2].str), (yyvsp[0].list)); }
#line 1784 "decl.tab.c"
    break;

  case 57: /* rule: K_SET quals ro ',' ro SEP strs  */
#line 104 "decl.y"
                                    { RuleOpnd o[2]; o[0] = (yyvsp[-4].ro); o[1] = (yyvsp[-2].ro); add_rule((yyvsp[-6].num), NULL, 2, o, NULL, (yyvsp[0].list)); rule_types((yyvsp[-5].list)); }
#line 1790 "decl.tab.c"
    break;

  case 58: /* rule: K_ARITH ro ',' ro ',' ro SEP strs  */
#line 106 "decl.y"
                                    { RuleOpnd o[3]; o[0] = (yyvsp[-6].ro); o[1] = (yyvsp[-4].ro); o[2] = (yyvsp[-2].ro); add_rule((yyvsp[-7].num), NULL, 3, o, NULL, (yyvsp[0].list)); }
#line 1796 "decl.tab.c"
    break;

  case 59: /* strs: STR  */
#line 108 "decl.y"
                                    { (yyval.list) = str_append(NULL, (yyvsp[0].str)); }
#line 1802 "decl.tab.c"
    break;

  case 60: /* strs: strs STR  */
#line 109 "decl.y"
                                    { (yyval.list) = str_append((yyvsp[-1].list), (yyvsp[0].str)); }
#line 1808 "decl.tab.c"
    break;

  case 61: /* ro: ID  */
#line 111 "decl.y"
                                    { (yyval.ro) = ropnd(RO_VAR, (yyvsp[0].str)); }
#line 1814 "decl.tab.c"
    break;

  case 62: /* ro: '#' ID  */
#line 112 "decl.y"
                                    { (yyval.ro) = ropnd(RO_IMM, (yyvsp[0].str)); }
#line 1820 "decl.tab.c"
    break;

  case 63: /* ro: '#' ID '[' NUM ':' NUM ']'  */
#line 113 "decl.y"
                                    { (yyval.ro) = ropnd(RO_IMM, (yyvsp[-5].str)); (yyval.ro).lo = strtoll((yyvsp[-3].str), NULL, 0); (yyval.ro).hi = strtoll((yyvsp[-1].str), NULL, 0);
                                      if((yyval.ro).lo > (yyval.ro).hi) decl_error(decl_line, "範囲 [%s:%s] の下限が上限より大きいです", (yyvsp[-3].str), (yyvsp[-1].str)); }
#line 1827 "decl.tab.c"
    break;

  case 64: /* ro: NUM  */
#line 115 "decl.y"
                                    { (yyval.ro) = ropnd(RO_NUM, (yyvsp[0].str)); }
#line 1833 "decl.tab.c"
    break;

  case 65: /* ro: STR  */
#line 116 "decl.y"
                                    { (yyval.ro) = ropnd(RO_TEXT, (yyvsp[0].str)); }
#line 1839 "decl.tab.c"
    break;


#line 1843 "decl.tab.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken};
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == -1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *,
                             YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (yymsg)
              {
                yysyntax_error_status
                  = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
                yymsgp = yymsg;
              }
            else
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = YYENOMEM;
              }
          }
        yyerror (yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
  return yyresult;
}

#line 118 "decl.y"

