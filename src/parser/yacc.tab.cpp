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
#define YYPURE 2

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"

#include "ast.h"
#include "yacc.tab.h"
#include <iostream>
#include <memory>

int yylex(YYSTYPE *yylval, YYLTYPE *yylloc);

void yyerror(YYLTYPE *locp, const char* s) {
    std::cerr << "Parser Error at line " << locp->first_line << " column " << locp->first_column << ": " << s << std::endl;
}

using namespace ast;

#line 86 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"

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

#include "yacc.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_SHOW = 3,                       /* SHOW  */
  YYSYMBOL_TABLES = 4,                     /* TABLES  */
  YYSYMBOL_CREATE = 5,                     /* CREATE  */
  YYSYMBOL_TABLE = 6,                      /* TABLE  */
  YYSYMBOL_DROP = 7,                       /* DROP  */
  YYSYMBOL_DESC = 8,                       /* DESC  */
  YYSYMBOL_INSERT = 9,                     /* INSERT  */
  YYSYMBOL_INTO = 10,                      /* INTO  */
  YYSYMBOL_VALUES = 11,                    /* VALUES  */
  YYSYMBOL_DELETE = 12,                    /* DELETE  */
  YYSYMBOL_FROM = 13,                      /* FROM  */
  YYSYMBOL_ASC = 14,                       /* ASC  */
  YYSYMBOL_DESC_ORDER = 15,                /* DESC_ORDER  */
  YYSYMBOL_ORDER = 16,                     /* ORDER  */
  YYSYMBOL_BY = 17,                        /* BY  */
  YYSYMBOL_IN = 18,                        /* IN  */
  YYSYMBOL_LIMIT = 19,                     /* LIMIT  */
  YYSYMBOL_WHERE = 20,                     /* WHERE  */
  YYSYMBOL_UPDATE = 21,                    /* UPDATE  */
  YYSYMBOL_SET = 22,                       /* SET  */
  YYSYMBOL_SELECT = 23,                    /* SELECT  */
  YYSYMBOL_INT = 24,                       /* INT  */
  YYSYMBOL_CHAR = 25,                      /* CHAR  */
  YYSYMBOL_FLOAT = 26,                     /* FLOAT  */
  YYSYMBOL_INDEX = 27,                     /* INDEX  */
  YYSYMBOL_AND = 28,                       /* AND  */
  YYSYMBOL_JOIN = 29,                      /* JOIN  */
  YYSYMBOL_SEMI = 30,                      /* SEMI  */
  YYSYMBOL_ON = 31,                        /* ON  */
  YYSYMBOL_EXIT = 32,                      /* EXIT  */
  YYSYMBOL_HELP = 33,                      /* HELP  */
  YYSYMBOL_TXN_BEGIN = 34,                 /* TXN_BEGIN  */
  YYSYMBOL_TXN_COMMIT = 35,                /* TXN_COMMIT  */
  YYSYMBOL_TXN_ABORT = 36,                 /* TXN_ABORT  */
  YYSYMBOL_TXN_ROLLBACK = 37,              /* TXN_ROLLBACK  */
  YYSYMBOL_ORDER_BY = 38,                  /* ORDER_BY  */
  YYSYMBOL_ENABLE_NESTLOOP = 39,           /* ENABLE_NESTLOOP  */
  YYSYMBOL_ENABLE_SORTMERGE = 40,          /* ENABLE_SORTMERGE  */
  YYSYMBOL_STATIC_CHECKPOINT = 41,         /* STATIC_CHECKPOINT  */
  YYSYMBOL_EXPLAIN = 42,                   /* EXPLAIN  */
  YYSYMBOL_OUTPUT_FILE = 43,               /* OUTPUT_FILE  */
  YYSYMBOL_OFF = 44,                       /* OFF  */
  YYSYMBOL_LOAD = 45,                      /* LOAD  */
  YYSYMBOL_AVG = 46,                       /* AVG  */
  YYSYMBOL_SUM = 47,                       /* SUM  */
  YYSYMBOL_COUNT = 48,                     /* COUNT  */
  YYSYMBOL_MAX = 49,                       /* MAX  */
  YYSYMBOL_MIN = 50,                       /* MIN  */
  YYSYMBOL_AS = 51,                        /* AS  */
  YYSYMBOL_GROUP = 52,                     /* GROUP  */
  YYSYMBOL_HAVING = 53,                    /* HAVING  */
  YYSYMBOL_LEQ = 54,                       /* LEQ  */
  YYSYMBOL_NEQ = 55,                       /* NEQ  */
  YYSYMBOL_GEQ = 56,                       /* GEQ  */
  YYSYMBOL_T_EOF = 57,                     /* T_EOF  */
  YYSYMBOL_IDENTIFIER = 58,                /* IDENTIFIER  */
  YYSYMBOL_VALUE_STRING = 59,              /* VALUE_STRING  */
  YYSYMBOL_PATH_VALUE = 60,                /* PATH_VALUE  */
  YYSYMBOL_VALUE_INT = 61,                 /* VALUE_INT  */
  YYSYMBOL_VALUE_FLOAT = 62,               /* VALUE_FLOAT  */
  YYSYMBOL_VALUE_BOOL = 63,                /* VALUE_BOOL  */
  YYSYMBOL_64_ = 64,                       /* ';'  */
  YYSYMBOL_65_ = 65,                       /* '='  */
  YYSYMBOL_66_ = 66,                       /* '('  */
  YYSYMBOL_67_ = 67,                       /* ')'  */
  YYSYMBOL_68_ = 68,                       /* ','  */
  YYSYMBOL_69_ = 69,                       /* '.'  */
  YYSYMBOL_70_ = 70,                       /* '*'  */
  YYSYMBOL_71_ = 71,                       /* '<'  */
  YYSYMBOL_72_ = 72,                       /* '>'  */
  YYSYMBOL_YYACCEPT = 73,                  /* $accept  */
  YYSYMBOL_start = 74,                     /* start  */
  YYSYMBOL_stmt = 75,                      /* stmt  */
  YYSYMBOL_txnStmt = 76,                   /* txnStmt  */
  YYSYMBOL_loadStmt = 77,                  /* loadStmt  */
  YYSYMBOL_dbStmt = 78,                    /* dbStmt  */
  YYSYMBOL_setStmt = 79,                   /* setStmt  */
  YYSYMBOL_ddl = 80,                       /* ddl  */
  YYSYMBOL_dml = 81,                       /* dml  */
  YYSYMBOL_fieldList = 82,                 /* fieldList  */
  YYSYMBOL_colNameList = 83,               /* colNameList  */
  YYSYMBOL_field = 84,                     /* field  */
  YYSYMBOL_type = 85,                      /* type  */
  YYSYMBOL_valueList = 86,                 /* valueList  */
  YYSYMBOL_value = 87,                     /* value  */
  YYSYMBOL_condition = 88,                 /* condition  */
  YYSYMBOL_optGroupClause = 89,            /* optGroupClause  */
  YYSYMBOL_GroupColList = 90,              /* GroupColList  */
  YYSYMBOL_optHavingClause = 91,           /* optHavingClause  */
  YYSYMBOL_havingConditions = 92,          /* havingConditions  */
  YYSYMBOL_optWhereClause = 93,            /* optWhereClause  */
  YYSYMBOL_whereClause = 94,               /* whereClause  */
  YYSYMBOL_col = 95,                       /* col  */
  YYSYMBOL_agg_type = 96,                  /* agg_type  */
  YYSYMBOL_colList = 97,                   /* colList  */
  YYSYMBOL_op = 98,                        /* op  */
  YYSYMBOL_expr = 99,                      /* expr  */
  YYSYMBOL_setClauses = 100,               /* setClauses  */
  YYSYMBOL_setClause = 101,                /* setClause  */
  YYSYMBOL_selector = 102,                 /* selector  */
  YYSYMBOL_tableList = 103,                /* tableList  */
  YYSYMBOL_opt_order_clause = 104,         /* opt_order_clause  */
  YYSYMBOL_order_list = 105,               /* order_list  */
  YYSYMBOL_order_item = 106,               /* order_item  */
  YYSYMBOL_opt_asc_desc = 107,             /* opt_asc_desc  */
  YYSYMBOL_opt_limit_clause = 108,         /* opt_limit_clause  */
  YYSYMBOL_set_knob_type = 109,            /* set_knob_type  */
  YYSYMBOL_tbName = 110,                   /* tbName  */
  YYSYMBOL_colName = 111                   /* colName  */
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
         || (defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL \
             && defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
  YYLTYPE yyls_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE) \
             + YYSIZEOF (YYLTYPE)) \
      + 2 * YYSTACK_GAP_MAXIMUM)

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
#define YYFINAL  58
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   218

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  73
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  39
/* YYNRULES -- Number of rules.  */
#define YYNRULES  113
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  218

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   318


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
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
      66,    67,    70,     2,    68,     2,    69,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,    64,
      71,    65,    72,     2,     2,     2,     2,     2,     2,     2,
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
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,    81,    81,    87,    94,    99,   104,   112,   113,   114,
     115,   116,   117,   121,   125,   129,   133,   137,   144,   151,
     158,   163,   171,   175,   179,   183,   187,   191,   198,   202,
     206,   210,   217,   227,   231,   238,   242,   249,   256,   260,
     264,   271,   275,   282,   286,   290,   294,   301,   305,   312,
     314,   321,   325,   332,   334,   341,   346,   353,   354,   361,
     365,   372,   376,   380,   384,   388,   392,   396,   400,   404,
     408,   416,   420,   424,   428,   432,   440,   444,   451,   455,
     459,   463,   467,   471,   478,   482,   489,   493,   500,   507,
     511,   518,   524,   530,   537,   545,   553,   562,   570,   582,
     586,   590,   594,   601,   608,   609,   610,   614,   618,   622,
     623,   624,   627,   629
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
  "\"end of file\"", "error", "\"invalid token\"", "SHOW", "TABLES",
  "CREATE", "TABLE", "DROP", "DESC", "INSERT", "INTO", "VALUES", "DELETE",
  "FROM", "ASC", "DESC_ORDER", "ORDER", "BY", "IN", "LIMIT", "WHERE",
  "UPDATE", "SET", "SELECT", "INT", "CHAR", "FLOAT", "INDEX", "AND",
  "JOIN", "SEMI", "ON", "EXIT", "HELP", "TXN_BEGIN", "TXN_COMMIT",
  "TXN_ABORT", "TXN_ROLLBACK", "ORDER_BY", "ENABLE_NESTLOOP",
  "ENABLE_SORTMERGE", "STATIC_CHECKPOINT", "EXPLAIN", "OUTPUT_FILE", "OFF",
  "LOAD", "AVG", "SUM", "COUNT", "MAX", "MIN", "AS", "GROUP", "HAVING",
  "LEQ", "NEQ", "GEQ", "T_EOF", "IDENTIFIER", "VALUE_STRING", "PATH_VALUE",
  "VALUE_INT", "VALUE_FLOAT", "VALUE_BOOL", "';'", "'='", "'('", "')'",
  "','", "'.'", "'*'", "'<'", "'>'", "$accept", "start", "stmt", "txnStmt",
  "loadStmt", "dbStmt", "setStmt", "ddl", "dml", "fieldList",
  "colNameList", "field", "type", "valueList", "value", "condition",
  "optGroupClause", "GroupColList", "optHavingClause", "havingConditions",
  "optWhereClause", "whereClause", "col", "agg_type", "colList", "op",
  "expr", "setClauses", "setClause", "selector", "tableList",
  "opt_order_clause", "order_list", "order_item", "opt_asc_desc",
  "opt_limit_clause", "set_knob_type", "tbName", "colName", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-105)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-113)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      88,    17,    16,    14,    -2,    10,   -26,   -26,    -6,    93,
    -105,  -105,  -105,  -105,  -105,  -105,    19,   -14,  -105,    54,
      -3,  -105,  -105,  -105,  -105,  -105,  -105,  -105,    51,   -26,
     -26,  -105,   -26,   -26,   -26,   -26,  -105,  -105,    48,  -105,
    -105,    30,    12,  -105,  -105,  -105,  -105,  -105,    21,  -105,
    -105,    13,    15,    75,    45,    64,    93,   116,  -105,  -105,
     -26,    61,    62,  -105,    63,   106,   111,    74,    70,    72,
     -32,   125,   -26,    74,    74,   123,   -26,  -105,    74,    74,
      74,    78,   107,  -105,  -105,   -15,  -105,    81,  -105,    83,
      79,    85,  -105,   -17,    89,   108,  -105,   -26,  -105,   -28,
    -105,    80,   -18,  -105,    31,    23,  -105,  -105,  -105,  -105,
    -105,  -105,   130,     4,     4,    74,  -105,    23,   109,    74,
     110,   -26,   133,   -26,   112,  -105,    74,   -17,  -105,    74,
    -105,   113,  -105,  -105,  -105,    74,  -105,    34,  -105,   107,
    -105,  -105,  -105,  -105,  -105,  -105,   107,   107,  -105,  -105,
      74,   114,    74,   -22,   -26,   118,   160,   127,  -105,   112,
    -105,   117,  -105,  -105,    23,  -105,  -105,  -105,  -105,  -105,
     131,  -105,   107,   153,   -13,  -105,   125,   107,   169,   127,
     119,  -105,    74,  -105,   107,   107,   156,   120,  -105,  -105,
     161,   174,   175,   169,  -105,  -105,  -105,  -105,   107,   125,
     107,   125,   132,  -105,   175,  -105,  -105,  -105,    98,   128,
    -105,  -105,  -105,  -105,  -105,  -105,   125,  -105
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       5,     4,    13,    14,    15,    16,     0,     0,     6,     0,
       0,    10,    12,     7,    11,     8,     9,    19,     0,     0,
       0,    17,     0,     0,     0,     0,   112,    24,     0,   109,
     110,   111,     0,    75,    71,    72,    74,    73,   113,    89,
      76,     0,    90,     0,     0,    62,     0,     0,     1,     2,
       0,     0,     0,    23,     0,     0,    57,     0,     3,     0,
       0,     0,     0,     0,     0,     0,     0,    27,     0,     0,
       0,     0,     0,    29,   113,    57,    86,     0,    20,     0,
       0,     0,    77,    57,    91,    61,    67,     0,    18,     0,
      33,     0,     0,    35,     0,     0,    45,    43,    44,    46,
      84,    59,    58,     0,     0,     0,    30,     0,    65,     0,
      63,     0,     0,     0,    49,    92,     0,    57,    22,     0,
      38,     0,    40,    37,    25,     0,    26,     0,    41,     0,
      82,    81,    83,    78,    79,    80,     0,     0,    87,    88,
       0,     0,     0,     0,     0,    93,     0,    53,    66,    49,
      34,     0,    36,    28,     0,    60,    85,    47,    48,    70,
      64,    68,     0,     0,     0,    94,     0,     0,   100,    53,
       0,    42,     0,    95,     0,     0,     0,    50,    51,    55,
      54,     0,   108,   100,    39,    69,    96,    97,     0,     0,
       0,     0,     0,    31,   108,    98,    52,    56,   106,    99,
     101,   107,    32,   104,   105,   103,     0,   102
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -105,  -105,  -105,  -105,  -105,  -105,  -105,  -105,  -105,  -105,
     115,    68,  -105,  -105,   -86,  -104,    39,  -105,    20,  -105,
     -79,  -105,    -9,  -105,  -105,    86,   -39,  -105,    87,   145,
     121,    11,  -105,   -11,  -105,    -1,  -105,    -5,   -63
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,    19,    20,    21,    22,    23,    24,    25,    26,    99,
     102,   100,   133,   137,   110,   111,   157,   187,   178,   190,
      83,   112,   113,    51,    52,   146,   114,    85,    86,    53,
      93,   192,   209,   210,   215,   203,    42,    54,    55
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      50,    37,    38,    82,    87,    82,   116,    91,    34,   172,
      95,    96,   121,   122,   124,   101,   103,   103,   185,   138,
      32,    27,    29,    35,    61,    62,    48,    63,    64,    65,
      66,   149,    36,    39,    40,   165,   173,    41,    89,   128,
     129,    33,    56,    30,    28,   186,    57,    50,   159,   134,
     135,   123,    87,   115,    58,    77,   151,    31,   140,   141,
     142,    59,    92,   158,    60,    90,   101,    94,   183,   143,
      67,    98,   162,   189,    68,   144,   145,    69,   181,    70,
     196,   197,   106,    71,   107,   108,   109,   169,    72,   171,
    -112,     1,    94,     2,   205,     3,   207,     4,   136,   135,
       5,   163,   164,     6,   130,   131,   132,   167,   168,     7,
       8,     9,   213,   214,    73,    74,   153,    81,   155,   195,
      10,    11,    12,    13,    14,    15,    76,    78,    79,    80,
      16,    82,    84,    17,   -21,    88,    97,   166,   166,    43,
      44,    45,    46,    47,   105,    18,   117,   125,   119,   174,
     118,    48,   120,    43,    44,    45,    46,    47,   139,   126,
     150,   152,   154,    49,   156,    48,   106,   188,   107,   108,
     109,    43,    44,    45,    46,    47,   175,   176,   180,   161,
     177,   170,   182,    48,   184,   191,   194,   198,   199,   200,
     206,   201,   208,   211,   202,   104,   216,   160,   179,   193,
     147,    75,   148,   212,   204,   217,     0,   208,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   127
};

static const yytype_int16 yycheck[] =
{
       9,     6,     7,    20,    67,    20,    85,    70,    10,    31,
      73,    74,    29,    30,    93,    78,    79,    80,    31,   105,
       6,     4,     6,    13,    29,    30,    58,    32,    33,    34,
      35,   117,    58,    39,    40,   139,    58,    43,    70,    67,
      68,    27,    23,    27,    27,    58,    60,    56,   127,    67,
      68,    68,   115,    68,     0,    60,   119,    41,    54,    55,
      56,    64,    71,   126,    13,    70,   129,    72,   172,    65,
      22,    76,   135,   177,    44,    71,    72,    65,   164,    66,
     184,   185,    59,    68,    61,    62,    63,   150,    13,   152,
      69,     3,    97,     5,   198,     7,   200,     9,    67,    68,
      12,    67,    68,    15,    24,    25,    26,   146,   147,    21,
      22,    23,    14,    15,    69,    51,   121,    11,   123,   182,
      32,    33,    34,    35,    36,    37,    10,    66,    66,    66,
      42,    20,    58,    45,    64,    63,    13,   146,   147,    46,
      47,    48,    49,    50,    66,    57,    65,    58,    69,   154,
      67,    58,    67,    46,    47,    48,    49,    50,    28,    51,
      51,    51,    29,    70,    52,    58,    59,   176,    61,    62,
      63,    46,    47,    48,    49,    50,    58,    17,    61,    66,
      53,    67,    51,    58,    31,    16,    67,    31,    68,    28,
     199,    17,   201,    61,    19,    80,    68,   129,   159,   179,
     114,    56,   115,   204,   193,   216,    -1,   216,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    97
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,     5,     7,     9,    12,    15,    21,    22,    23,
      32,    33,    34,    35,    36,    37,    42,    45,    57,    74,
      75,    76,    77,    78,    79,    80,    81,     4,    27,     6,
      27,    41,     6,    27,    10,    13,    58,   110,   110,    39,
      40,    43,   109,    46,    47,    48,    49,    50,    58,    70,
      95,    96,    97,   102,   110,   111,    23,    60,     0,    64,
      13,   110,   110,   110,   110,   110,   110,    22,    44,    65,
      66,    68,    13,    69,    51,   102,    10,   110,    66,    66,
      66,    11,    20,    93,    58,   100,   101,   111,    63,    70,
     110,   111,    95,   103,   110,   111,   111,    13,   110,    82,
      84,   111,    83,   111,    83,    66,    59,    61,    62,    63,
      87,    88,    94,    95,    99,    68,    93,    65,    67,    69,
      67,    29,    30,    68,    93,    58,    51,   103,    67,    68,
      24,    25,    26,    85,    67,    68,    67,    86,    87,    28,
      54,    55,    56,    65,    71,    72,    98,    98,   101,    87,
      51,   111,    51,   110,    29,   110,    52,    89,   111,    93,
      84,    66,   111,    67,    68,    88,    95,    99,    99,   111,
      67,   111,    31,    58,   110,    58,    17,    53,    91,    89,
      61,    87,    51,    88,    31,    31,    58,    90,    95,    88,
      92,    16,   104,    91,    67,   111,    88,    88,    31,    68,
      28,    17,    19,   108,   104,    88,    95,    88,    95,   105,
     106,    61,   108,    14,    15,   107,    68,   106
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    73,    74,    74,    74,    74,    74,    75,    75,    75,
      75,    75,    75,    76,    76,    76,    76,    76,    77,    78,
      79,    79,    80,    80,    80,    80,    80,    80,    81,    81,
      81,    81,    81,    82,    82,    83,    83,    84,    85,    85,
      85,    86,    86,    87,    87,    87,    87,    88,    88,    89,
      89,    90,    90,    91,    91,    92,    92,    93,    93,    94,
      94,    95,    95,    95,    95,    95,    95,    95,    95,    95,
      95,    96,    96,    96,    96,    96,    97,    97,    98,    98,
      98,    98,    98,    98,    99,    99,   100,   100,   101,   102,
     102,   103,   103,   103,   103,   103,   103,   103,   103,   104,
     104,   105,   105,   106,   107,   107,   107,   108,   108,   109,
     109,   109,   110,   111
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     3,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     2,     4,     2,
       4,     3,     6,     3,     2,     6,     6,     4,     7,     4,
       5,     9,    10,     1,     3,     1,     3,     2,     1,     4,
       1,     1,     3,     1,     1,     1,     1,     3,     3,     0,
       3,     1,     3,     0,     2,     1,     3,     0,     2,     1,
       3,     3,     1,     4,     6,     4,     5,     3,     6,     8,
       6,     1,     1,     1,     1,     1,     1,     3,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     3,     3,     1,
       1,     1,     2,     3,     4,     5,     6,     6,     7,     3,
       0,     1,     3,     2,     1,     1,     0,     2,     0,     1,
       1,     1,     1,     1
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
        yyerror (&yylloc, YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF

/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)                                \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;        \
          (Current).first_column = YYRHSLOC (Rhs, 1).first_column;      \
          (Current).last_line    = YYRHSLOC (Rhs, N).last_line;         \
          (Current).last_column  = YYRHSLOC (Rhs, N).last_column;       \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).first_line   = (Current).last_line   =              \
            YYRHSLOC (Rhs, 0).last_line;                                \
          (Current).first_column = (Current).last_column =              \
            YYRHSLOC (Rhs, 0).last_column;                              \
        }                                                               \
    while (0)
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K])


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


/* YYLOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

# ifndef YYLOCATION_PRINT

#  if defined YY_LOCATION_PRINT

   /* Temporary convenience wrapper in case some people defined the
      undocumented and private YY_LOCATION_PRINT macros.  */
#   define YYLOCATION_PRINT(File, Loc)  YY_LOCATION_PRINT(File, *(Loc))

#  elif defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL

/* Print *YYLOCP on YYO.  Private, do not rely on its existence. */

YY_ATTRIBUTE_UNUSED
static int
yy_location_print_ (FILE *yyo, YYLTYPE const * const yylocp)
{
  int res = 0;
  int end_col = 0 != yylocp->last_column ? yylocp->last_column - 1 : 0;
  if (0 <= yylocp->first_line)
    {
      res += YYFPRINTF (yyo, "%d", yylocp->first_line);
      if (0 <= yylocp->first_column)
        res += YYFPRINTF (yyo, ".%d", yylocp->first_column);
    }
  if (0 <= yylocp->last_line)
    {
      if (yylocp->first_line < yylocp->last_line)
        {
          res += YYFPRINTF (yyo, "-%d", yylocp->last_line);
          if (0 <= end_col)
            res += YYFPRINTF (yyo, ".%d", end_col);
        }
      else if (0 <= end_col && yylocp->first_column < end_col)
        res += YYFPRINTF (yyo, "-%d", end_col);
    }
  return res;
}

#   define YYLOCATION_PRINT  yy_location_print_

    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT(File, Loc)  YYLOCATION_PRINT(File, &(Loc))

#  else

#   define YYLOCATION_PRINT(File, Loc) ((void) 0)
    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT  YYLOCATION_PRINT

#  endif
# endif /* !defined YYLOCATION_PRINT */


# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, Location); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (yylocationp);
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
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  YYLOCATION_PRINT (yyo, yylocationp);
  YYFPRINTF (yyo, ": ");
  yy_symbol_value_print (yyo, yykind, yyvaluep, yylocationp);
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
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp, YYLTYPE *yylsp,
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
                       &yyvsp[(yyi + 1) - (yynrhs)],
                       &(yylsp[(yyi + 1) - (yynrhs)]));
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, yylsp, Rule); \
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
  YYLTYPE *yylloc;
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
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, YYLTYPE *yylocationp)
{
  YY_USE (yyvaluep);
  YY_USE (yylocationp);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}






/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
/* Lookahead token kind.  */
int yychar;


/* The semantic value of the lookahead symbol.  */
/* Default value used for initialization, for pacifying older GCCs
   or non-GCC compilers.  */
YY_INITIAL_VALUE (static YYSTYPE yyval_default;)
YYSTYPE yylval YY_INITIAL_VALUE (= yyval_default);

/* Location data for the lookahead symbol.  */
static YYLTYPE yyloc_default
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
YYLTYPE yylloc = yyloc_default;

    /* Number of syntax errors so far.  */
    int yynerrs = 0;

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

    /* The location stack: array, bottom, top.  */
    YYLTYPE yylsa[YYINITDEPTH];
    YYLTYPE *yyls = yylsa;
    YYLTYPE *yylsp = yyls;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;
  YYLTYPE yyloc;

  /* The locations where the error started and ended.  */
  YYLTYPE yyerror_range[3];

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N), yylsp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  yylsp[0] = yylloc;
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
        YYLTYPE *yyls1 = yyls;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yyls1, yysize * YYSIZEOF (*yylsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
        yyls = yyls1;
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
        YYSTACK_RELOCATE (yyls_alloc, yyls);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;
      yylsp = yyls + yysize - 1;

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
      yychar = yylex (&yylval, &yylloc);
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
      yyerror_range[1] = yylloc;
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
  *++yylsp = yylloc;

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

  /* Default location. */
  YYLLOC_DEFAULT (yyloc, (yylsp - yylen), yylen);
  yyerror_range[1] = yyloc;
  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* start: stmt ';'  */
#line 82 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        parse_tree = (yyvsp[-1].sv_node);
        YYACCEPT;
    }
#line 1734 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 3: /* start: SET OUTPUT_FILE OFF  */
#line 88 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        auto knob_type = OutputFile;
        parse_tree = std::make_shared<SetStmt>(knob_type, false);
        YYACCEPT;
    }
#line 1744 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 4: /* start: HELP  */
#line 95 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        parse_tree = std::make_shared<Help>();
        YYACCEPT;
    }
#line 1753 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 5: /* start: EXIT  */
#line 100 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
#line 1762 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 6: /* start: T_EOF  */
#line 105 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
#line 1771 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 13: /* txnStmt: TXN_BEGIN  */
#line 122 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnBegin>();
    }
#line 1779 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 14: /* txnStmt: TXN_COMMIT  */
#line 126 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnCommit>();
    }
#line 1787 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 15: /* txnStmt: TXN_ABORT  */
#line 130 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnAbort>();
    }
#line 1795 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 16: /* txnStmt: TXN_ROLLBACK  */
#line 134 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnRollback>();
    }
#line 1803 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 17: /* txnStmt: CREATE STATIC_CHECKPOINT  */
#line 138 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateCheckpoint>();
    }
#line 1811 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 18: /* loadStmt: LOAD PATH_VALUE INTO tbName  */
#line 145 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<LoadStmt>((yyvsp[-2].sv_path), (yyvsp[0].sv_str));
    }
#line 1819 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 19: /* dbStmt: SHOW TABLES  */
#line 152 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowTables>();
    }
#line 1827 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 20: /* setStmt: SET set_knob_type '=' VALUE_BOOL  */
#line 159 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SetStmt>((yyvsp[-2].sv_setKnobType), (yyvsp[0].sv_bool));
    }
#line 1835 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 21: /* setStmt: SET OUTPUT_FILE OFF  */
#line 164 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        auto knob_type = OutputFile;
        (yyval.sv_node) = std::make_shared<SetStmt>(knob_type, false);
    }
#line 1844 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 22: /* ddl: CREATE TABLE tbName '(' fieldList ')'  */
#line 172 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateTable>((yyvsp[-3].sv_str), (yyvsp[-1].sv_fields));
    }
#line 1852 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 23: /* ddl: DROP TABLE tbName  */
#line 176 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropTable>((yyvsp[0].sv_str));
    }
#line 1860 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 24: /* ddl: DESC_ORDER tbName  */
#line 180 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DescTable>((yyvsp[0].sv_str));
    }
#line 1868 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 25: /* ddl: CREATE INDEX tbName '(' colNameList ')'  */
#line 184 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1876 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 26: /* ddl: DROP INDEX tbName '(' colNameList ')'  */
#line 188 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1884 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 27: /* ddl: SHOW INDEX FROM tbName  */
#line 192 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowIndex>((yyvsp[0].sv_str));
    }
#line 1892 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 28: /* dml: INSERT INTO tbName VALUES '(' valueList ')'  */
#line 199 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<InsertStmt>((yyvsp[-4].sv_str), (yyvsp[-1].sv_vals));
    }
#line 1900 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 29: /* dml: DELETE FROM tbName optWhereClause  */
#line 203 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DeleteStmt>((yyvsp[-1].sv_str), (yyvsp[0].sv_conds));
    }
#line 1908 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 30: /* dml: UPDATE tbName SET setClauses optWhereClause  */
#line 207 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<UpdateStmt>((yyvsp[-3].sv_str), (yyvsp[-1].sv_set_clauses), (yyvsp[0].sv_conds));
    }
#line 1916 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 31: /* dml: SELECT selector FROM tableList optWhereClause optGroupClause optHavingClause opt_order_clause opt_limit_clause  */
#line 211 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        auto select_stmt = std::make_shared<SelectStmt>((yyvsp[-7].sv_cols), (yyvsp[-5].sv_table_list).tables, (yyvsp[-4].sv_conds), (yyvsp[-3].sv_group_by_Clause), (yyvsp[-2].sv_having_clause), (yyvsp[-1].sv_orderby), (yyvsp[0].sv_int));
        select_stmt->jointree = (yyvsp[-5].sv_table_list).joins;
        select_stmt->table_aliases = (yyvsp[-5].sv_table_list).table_aliases;
        (yyval.sv_node) = select_stmt;
    }
#line 1927 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 32: /* dml: EXPLAIN SELECT selector FROM tableList optWhereClause optGroupClause optHavingClause opt_order_clause opt_limit_clause  */
#line 218 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        auto select_stmt = std::make_shared<SelectStmt>((yyvsp[-7].sv_cols), (yyvsp[-5].sv_table_list).tables, (yyvsp[-4].sv_conds), (yyvsp[-3].sv_group_by_Clause), (yyvsp[-2].sv_having_clause), (yyvsp[-1].sv_orderby), (yyvsp[0].sv_int));
        select_stmt->jointree = (yyvsp[-5].sv_table_list).joins;
        select_stmt->table_aliases = (yyvsp[-5].sv_table_list).table_aliases;
        (yyval.sv_node) = std::make_shared<ExplainStmt>(select_stmt);
    }
#line 1938 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 33: /* fieldList: field  */
#line 228 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_fields) = std::vector<std::shared_ptr<Field>>{(yyvsp[0].sv_field)};
    }
#line 1946 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 34: /* fieldList: fieldList ',' field  */
#line 232 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_fields).push_back((yyvsp[0].sv_field));
    }
#line 1954 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 35: /* colNameList: colName  */
#line 239 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_strs) = std::vector<std::string>{(yyvsp[0].sv_str)};
    }
#line 1962 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 36: /* colNameList: colNameList ',' colName  */
#line 243 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_strs).push_back((yyvsp[0].sv_str));
    }
#line 1970 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 37: /* field: colName type  */
#line 250 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_field) = std::make_shared<ColDef>((yyvsp[-1].sv_str), (yyvsp[0].sv_type_len));
    }
#line 1978 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 38: /* type: INT  */
#line 257 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_INT, sizeof(int));
    }
#line 1986 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 39: /* type: CHAR '(' VALUE_INT ')'  */
#line 261 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_STRING, (yyvsp[-1].sv_int));
    }
#line 1994 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 40: /* type: FLOAT  */
#line 265 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_FLOAT, sizeof(float));
    }
#line 2002 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 41: /* valueList: value  */
#line 272 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_vals) = std::vector<std::shared_ptr<Value>>{(yyvsp[0].sv_val)};
    }
#line 2010 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 42: /* valueList: valueList ',' value  */
#line 276 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_vals).push_back((yyvsp[0].sv_val));
    }
#line 2018 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 43: /* value: VALUE_INT  */
#line 283 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<IntLit>((yyvsp[0].sv_int));
    }
#line 2026 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 44: /* value: VALUE_FLOAT  */
#line 287 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<FloatLit>((yyvsp[0].sv_float));
    }
#line 2034 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 45: /* value: VALUE_STRING  */
#line 291 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<StringLit>((yyvsp[0].sv_str));
    }
#line 2042 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 46: /* value: VALUE_BOOL  */
#line 295 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<BoolLit>((yyvsp[0].sv_bool));
    }
#line 2050 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 47: /* condition: col op expr  */
#line 302 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_cond) = std::make_shared<BinaryExpr>((yyvsp[-2].sv_col), (yyvsp[-1].sv_comp_op), (yyvsp[0].sv_expr));
    }
#line 2058 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 48: /* condition: expr op expr  */
#line 306 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_cond) = std::make_shared<BinaryExpr>((yyvsp[-2].sv_expr), (yyvsp[-1].sv_comp_op), (yyvsp[0].sv_expr));
    }
#line 2066 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 49: /* optGroupClause: %empty  */
#line 312 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                  { (yyval.sv_group_by_Clause) = nullptr; }
#line 2072 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 50: /* optGroupClause: GROUP BY GroupColList  */
#line 315 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
       (yyval.sv_group_by_Clause) = std::make_shared<GroupByClause>((yyvsp[0].sv_cols));
    }
#line 2080 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 51: /* GroupColList: col  */
#line 322 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[0].sv_col)};
    }
#line 2088 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 52: /* GroupColList: GroupColList ',' col  */
#line 326 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_cols).push_back((yyvsp[0].sv_col));
    }
#line 2096 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 53: /* optHavingClause: %empty  */
#line 332 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                  { (yyval.sv_having_clause) = nullptr; }
#line 2102 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 54: /* optHavingClause: HAVING havingConditions  */
#line 335 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_having_clause) = std::make_shared<HavingClause>((yyvsp[0].sv_conds));
    }
#line 2110 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 55: /* havingConditions: condition  */
#line 342 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)};
    }
#line 2118 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 56: /* havingConditions: havingConditions AND condition  */
#line 347 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_conds).push_back((yyvsp[0].sv_cond));
    }
#line 2126 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 57: /* optWhereClause: %empty  */
#line 353 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2132 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 58: /* optWhereClause: WHERE whereClause  */
#line 355 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_conds) = (yyvsp[0].sv_conds);
    }
#line 2140 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 59: /* whereClause: condition  */
#line 362 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)};
    }
#line 2148 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 60: /* whereClause: whereClause AND condition  */
#line 366 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_conds).push_back((yyvsp[0].sv_cond));
    }
#line 2156 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 61: /* col: tbName '.' colName  */
#line 373 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 2164 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 62: /* col: colName  */
#line 377 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[0].sv_str));
    }
#line 2172 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 63: /* col: agg_type '(' colName ')'  */
#line 381 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-1].sv_str), (yyvsp[-3].sv_agg_type));
    }
#line 2180 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 64: /* col: agg_type '(' tbName '.' colName ')'  */
#line 385 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-1].sv_str), (yyvsp[-5].sv_agg_type));
    }
#line 2188 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 65: /* col: agg_type '(' '*' ')'  */
#line 389 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", "*", (yyvsp[-3].sv_agg_type));
    }
#line 2196 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 66: /* col: tbName '.' colName AS colName  */
#line 393 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-4].sv_str), (yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 2204 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 67: /* col: colName AS colName  */
#line 397 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 2212 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 68: /* col: agg_type '(' colName ')' AS colName  */
#line 401 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-3].sv_str), (yyvsp[-5].sv_agg_type), (yyvsp[0].sv_str));
    }
#line 2220 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 69: /* col: agg_type '(' tbName '.' colName ')' AS colName  */
#line 405 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-5].sv_str), (yyvsp[-3].sv_str), (yyvsp[-7].sv_agg_type), (yyvsp[0].sv_str));
    }
#line 2228 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 70: /* col: agg_type '(' '*' ')' AS colName  */
#line 409 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", "*", (yyvsp[-5].sv_agg_type), (yyvsp[0].sv_str));
    }
#line 2236 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 71: /* agg_type: SUM  */
#line 417 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::SUM;
    }
#line 2244 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 72: /* agg_type: COUNT  */
#line 421 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::COUNT;
    }
#line 2252 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 73: /* agg_type: MIN  */
#line 425 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::MIN;
    }
#line 2260 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 74: /* agg_type: MAX  */
#line 429 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::MAX;
    }
#line 2268 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 75: /* agg_type: AVG  */
#line 433 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::AVG;
    }
#line 2276 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 76: /* colList: col  */
#line 441 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[0].sv_col)};
    }
#line 2284 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 77: /* colList: colList ',' col  */
#line 445 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_cols).push_back((yyvsp[0].sv_col));
    }
#line 2292 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 78: /* op: '='  */
#line 452 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_EQ;
    }
#line 2300 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 79: /* op: '<'  */
#line 456 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LT;
    }
#line 2308 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 80: /* op: '>'  */
#line 460 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GT;
    }
#line 2316 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 81: /* op: NEQ  */
#line 464 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_NE;
    }
#line 2324 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 82: /* op: LEQ  */
#line 468 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LE;
    }
#line 2332 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 83: /* op: GEQ  */
#line 472 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GE;
    }
#line 2340 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 84: /* expr: value  */
#line 479 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_val));
    }
#line 2348 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 85: /* expr: col  */
#line 483 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_col));
    }
#line 2356 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 86: /* setClauses: setClause  */
#line 490 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses) = std::vector<std::shared_ptr<SetClause>>{(yyvsp[0].sv_set_clause)};
    }
#line 2364 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 87: /* setClauses: setClauses ',' setClause  */
#line 494 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses).push_back((yyvsp[0].sv_set_clause));
    }
#line 2372 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 88: /* setClause: colName '=' value  */
#line 501 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-2].sv_str), (yyvsp[0].sv_val));
    }
#line 2380 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 89: /* selector: '*'  */
#line 508 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_cols) = {};
    }
#line 2388 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 90: /* selector: colList  */
#line 512 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_cols) = (yyvsp[0].sv_cols);
    }
#line 2396 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 91: /* tableList: tbName  */
#line 519 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = std::vector<std::string>{(yyvsp[0].sv_str)};
        (yyval.sv_table_list).joins = std::vector<std::shared_ptr<JoinExpr>>{};
        (yyval.sv_table_list).table_aliases = std::map<std::string, std::string>{};
    }
#line 2406 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 92: /* tableList: tbName IDENTIFIER  */
#line 525 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = std::vector<std::string>{(yyvsp[-1].sv_str)};
        (yyval.sv_table_list).joins = std::vector<std::shared_ptr<JoinExpr>>{};
        (yyval.sv_table_list).table_aliases = std::map<std::string, std::string>{{(yyvsp[0].sv_str), (yyvsp[-1].sv_str)}};
    }
#line 2416 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 93: /* tableList: tableList ',' tbName  */
#line 531 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = (yyvsp[-2].sv_table_list).tables;
        (yyval.sv_table_list).tables.push_back((yyvsp[0].sv_str));
        (yyval.sv_table_list).joins = (yyvsp[-2].sv_table_list).joins;
        (yyval.sv_table_list).table_aliases = (yyvsp[-2].sv_table_list).table_aliases;
    }
#line 2427 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 94: /* tableList: tableList ',' tbName IDENTIFIER  */
#line 538 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = (yyvsp[-3].sv_table_list).tables;
        (yyval.sv_table_list).tables.push_back((yyvsp[-1].sv_str));
        (yyval.sv_table_list).joins = (yyvsp[-3].sv_table_list).joins;
        (yyval.sv_table_list).table_aliases = (yyvsp[-3].sv_table_list).table_aliases;
        (yyval.sv_table_list).table_aliases[(yyvsp[0].sv_str)] = (yyvsp[-1].sv_str);
    }
#line 2439 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 95: /* tableList: tableList JOIN tbName ON condition  */
#line 546 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = (yyvsp[-4].sv_table_list).tables;
        (yyval.sv_table_list).tables.push_back((yyvsp[-2].sv_str));
        (yyval.sv_table_list).joins = (yyvsp[-4].sv_table_list).joins;
        (yyval.sv_table_list).joins.push_back(std::make_shared<JoinExpr>((yyvsp[-4].sv_table_list).tables.back(), (yyvsp[-2].sv_str), std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)}, INNER_JOIN));
        (yyval.sv_table_list).table_aliases = (yyvsp[-4].sv_table_list).table_aliases;
    }
#line 2451 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 96: /* tableList: tableList JOIN tbName IDENTIFIER ON condition  */
#line 554 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = (yyvsp[-5].sv_table_list).tables;
        (yyval.sv_table_list).tables.push_back((yyvsp[-3].sv_str));
        (yyval.sv_table_list).joins = (yyvsp[-5].sv_table_list).joins;
        (yyval.sv_table_list).joins.push_back(std::make_shared<JoinExpr>((yyvsp[-5].sv_table_list).tables.back(), (yyvsp[-3].sv_str), std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)}, INNER_JOIN));
        (yyval.sv_table_list).table_aliases = (yyvsp[-5].sv_table_list).table_aliases;
        (yyval.sv_table_list).table_aliases[(yyvsp[-2].sv_str)] = (yyvsp[-3].sv_str);
    }
#line 2464 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 97: /* tableList: tableList SEMI JOIN tbName ON condition  */
#line 563 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = (yyvsp[-5].sv_table_list).tables;
        (yyval.sv_table_list).tables.push_back((yyvsp[-2].sv_str));
        (yyval.sv_table_list).joins = (yyvsp[-5].sv_table_list).joins;
        (yyval.sv_table_list).joins.push_back(std::make_shared<JoinExpr>((yyvsp[-5].sv_table_list).tables.back(), (yyvsp[-2].sv_str), std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)}, SEMI_JOIN));
        (yyval.sv_table_list).table_aliases = (yyvsp[-5].sv_table_list).table_aliases;
    }
#line 2476 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 98: /* tableList: tableList SEMI JOIN tbName IDENTIFIER ON condition  */
#line 571 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = (yyvsp[-6].sv_table_list).tables;
        (yyval.sv_table_list).tables.push_back((yyvsp[-3].sv_str));
        (yyval.sv_table_list).joins = (yyvsp[-6].sv_table_list).joins;
        (yyval.sv_table_list).joins.push_back(std::make_shared<JoinExpr>((yyvsp[-6].sv_table_list).tables.back(), (yyvsp[-3].sv_str), std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)}, SEMI_JOIN));
        (yyval.sv_table_list).table_aliases = (yyvsp[-6].sv_table_list).table_aliases;
        (yyval.sv_table_list).table_aliases[(yyvsp[-2].sv_str)] = (yyvsp[-3].sv_str);
    }
#line 2489 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 99: /* opt_order_clause: ORDER BY order_list  */
#line 583 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    { 
        (yyval.sv_orderby) = std::make_shared<OrderBy>((yyvsp[0].sv_orderby_items)); 
    }
#line 2497 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 100: /* opt_order_clause: %empty  */
#line 586 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                      { (yyval.sv_orderby) = nullptr; }
#line 2503 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 101: /* order_list: order_item  */
#line 591 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_orderby_items) = std::vector<std::shared_ptr<OrderByItem>>{(yyvsp[0].sv_orderby_item)};
    }
#line 2511 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 102: /* order_list: order_list ',' order_item  */
#line 595 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_orderby_items).push_back((yyvsp[0].sv_orderby_item));
    }
#line 2519 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 103: /* order_item: col opt_asc_desc  */
#line 602 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    { 
        (yyval.sv_orderby_item) = std::make_shared<OrderByItem>((yyvsp[-1].sv_col), (yyvsp[0].sv_orderby_dir));
    }
#line 2527 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 104: /* opt_asc_desc: ASC  */
#line 608 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                 { (yyval.sv_orderby_dir) = OrderBy_ASC;     }
#line 2533 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 105: /* opt_asc_desc: DESC_ORDER  */
#line 609 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                  { (yyval.sv_orderby_dir) = OrderBy_DESC;    }
#line 2539 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 106: /* opt_asc_desc: %empty  */
#line 610 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
            { (yyval.sv_orderby_dir) = OrderBy_DEFAULT; }
#line 2545 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 107: /* opt_limit_clause: LIMIT VALUE_INT  */
#line 615 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
    {
        (yyval.sv_int) = (yyvsp[0].sv_int);
    }
#line 2553 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 108: /* opt_limit_clause: %empty  */
#line 618 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                    { (yyval.sv_int) = -1; }
#line 2559 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 109: /* set_knob_type: ENABLE_NESTLOOP  */
#line 622 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                    { (yyval.sv_setKnobType) = EnableNestLoop; }
#line 2565 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 110: /* set_knob_type: ENABLE_SORTMERGE  */
#line 623 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                         { (yyval.sv_setKnobType) = EnableSortMerge; }
#line 2571 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;

  case 111: /* set_knob_type: OUTPUT_FILE  */
#line 624 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"
                    { (yyval.sv_setKnobType) = OutputFile; }
#line 2577 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"
    break;


#line 2581 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.tab.cpp"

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
  *++yylsp = yyloc;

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
          = {yyssp, yytoken, &yylloc};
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
        yyerror (&yylloc, yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

  yyerror_range[1] = yylloc;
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
                      yytoken, &yylval, &yylloc);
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

      yyerror_range[1] = *yylsp;
      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, yylsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  yyerror_range[2] = yylloc;
  ++yylsp;
  YYLLOC_DEFAULT (*yylsp, yyerror_range, 2);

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
  yyerror (&yylloc, YY_("memory exhausted"));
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
                  yytoken, &yylval, &yylloc);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, yylsp);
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

#line 630 "/home/sunnydoll/CLionProjects/db2025-amatilasdbLmsh/src/parser/yacc.y"

