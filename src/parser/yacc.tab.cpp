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
#line 1 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"

#include "ast.h"
#include "yacc.tab.h"
#include <iostream>
#include <memory>

int yylex(YYSTYPE *yylval, YYLTYPE *yylloc);

void yyerror(YYLTYPE *locp, const char* s) {
    std::cerr << "Parser Error at line " << locp->first_line << " column " << locp->first_column << ": " << s << std::endl;
}

using namespace ast;

#line 86 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"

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
  YYSYMBOL_AVG = 45,                       /* AVG  */
  YYSYMBOL_SUM = 46,                       /* SUM  */
  YYSYMBOL_COUNT = 47,                     /* COUNT  */
  YYSYMBOL_MAX = 48,                       /* MAX  */
  YYSYMBOL_MIN = 49,                       /* MIN  */
  YYSYMBOL_AS = 50,                        /* AS  */
  YYSYMBOL_GROUP = 51,                     /* GROUP  */
  YYSYMBOL_HAVING = 52,                    /* HAVING  */
  YYSYMBOL_LEQ = 53,                       /* LEQ  */
  YYSYMBOL_NEQ = 54,                       /* NEQ  */
  YYSYMBOL_GEQ = 55,                       /* GEQ  */
  YYSYMBOL_T_EOF = 56,                     /* T_EOF  */
  YYSYMBOL_IDENTIFIER = 57,                /* IDENTIFIER  */
  YYSYMBOL_VALUE_STRING = 58,              /* VALUE_STRING  */
  YYSYMBOL_VALUE_INT = 59,                 /* VALUE_INT  */
  YYSYMBOL_VALUE_FLOAT = 60,               /* VALUE_FLOAT  */
  YYSYMBOL_VALUE_BOOL = 61,                /* VALUE_BOOL  */
  YYSYMBOL_62_ = 62,                       /* ';'  */
  YYSYMBOL_63_ = 63,                       /* '='  */
  YYSYMBOL_64_ = 64,                       /* '('  */
  YYSYMBOL_65_ = 65,                       /* ')'  */
  YYSYMBOL_66_ = 66,                       /* ','  */
  YYSYMBOL_67_ = 67,                       /* '.'  */
  YYSYMBOL_68_ = 68,                       /* '*'  */
  YYSYMBOL_69_ = 69,                       /* '<'  */
  YYSYMBOL_70_ = 70,                       /* '>'  */
  YYSYMBOL_YYACCEPT = 71,                  /* $accept  */
  YYSYMBOL_start = 72,                     /* start  */
  YYSYMBOL_stmt = 73,                      /* stmt  */
  YYSYMBOL_txnStmt = 74,                   /* txnStmt  */
  YYSYMBOL_dbStmt = 75,                    /* dbStmt  */
  YYSYMBOL_setStmt = 76,                   /* setStmt  */
  YYSYMBOL_ddl = 77,                       /* ddl  */
  YYSYMBOL_dml = 78,                       /* dml  */
  YYSYMBOL_fieldList = 79,                 /* fieldList  */
  YYSYMBOL_colNameList = 80,               /* colNameList  */
  YYSYMBOL_field = 81,                     /* field  */
  YYSYMBOL_type = 82,                      /* type  */
  YYSYMBOL_valueList = 83,                 /* valueList  */
  YYSYMBOL_value = 84,                     /* value  */
  YYSYMBOL_condition = 85,                 /* condition  */
  YYSYMBOL_optGroupClause = 86,            /* optGroupClause  */
  YYSYMBOL_GroupColList = 87,              /* GroupColList  */
  YYSYMBOL_optHavingClause = 88,           /* optHavingClause  */
  YYSYMBOL_havingConditions = 89,          /* havingConditions  */
  YYSYMBOL_optWhereClause = 90,            /* optWhereClause  */
  YYSYMBOL_whereClause = 91,               /* whereClause  */
  YYSYMBOL_col = 92,                       /* col  */
  YYSYMBOL_agg_type = 93,                  /* agg_type  */
  YYSYMBOL_colList = 94,                   /* colList  */
  YYSYMBOL_op = 95,                        /* op  */
  YYSYMBOL_expr = 96,                      /* expr  */
  YYSYMBOL_setClauses = 97,                /* setClauses  */
  YYSYMBOL_setClause = 98,                 /* setClause  */
  YYSYMBOL_selector = 99,                  /* selector  */
  YYSYMBOL_tableList = 100,                /* tableList  */
  YYSYMBOL_opt_order_clause = 101,         /* opt_order_clause  */
  YYSYMBOL_order_list = 102,               /* order_list  */
  YYSYMBOL_order_item = 103,               /* order_item  */
  YYSYMBOL_opt_asc_desc = 104,             /* opt_asc_desc  */
  YYSYMBOL_opt_limit_clause = 105,         /* opt_limit_clause  */
  YYSYMBOL_set_knob_type = 106,            /* set_knob_type  */
  YYSYMBOL_tbName = 107,                   /* tbName  */
  YYSYMBOL_colName = 108                   /* colName  */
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
#define YYFINAL  55
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   195

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  71
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  38
/* YYNRULES -- Number of rules.  */
#define YYNRULES  107
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  205

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   316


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
      64,    65,    68,     2,    66,     2,    67,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,    62,
      69,    63,    70,     2,     2,     2,     2,     2,     2,     2,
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
      55,    56,    57,    58,    59,    60,    61
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,    80,    80,    86,    93,    98,   103,   111,   112,   113,
     114,   115,   119,   123,   127,   131,   135,   142,   149,   154,
     162,   166,   170,   174,   178,   182,   189,   193,   197,   201,
     208,   218,   222,   229,   233,   240,   247,   251,   255,   262,
     266,   273,   277,   281,   285,   292,   296,   303,   305,   312,
     316,   323,   325,   332,   337,   344,   345,   352,   356,   363,
     367,   371,   375,   379,   383,   387,   391,   395,   399,   407,
     411,   415,   419,   423,   431,   435,   442,   446,   450,   454,
     458,   462,   469,   473,   480,   484,   491,   498,   502,   509,
     515,   522,   530,   541,   545,   549,   553,   560,   567,   568,
     569,   573,   577,   581,   582,   583,   586,   588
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
  "AVG", "SUM", "COUNT", "MAX", "MIN", "AS", "GROUP", "HAVING", "LEQ",
  "NEQ", "GEQ", "T_EOF", "IDENTIFIER", "VALUE_STRING", "VALUE_INT",
  "VALUE_FLOAT", "VALUE_BOOL", "';'", "'='", "'('", "')'", "','", "'.'",
  "'*'", "'<'", "'>'", "$accept", "start", "stmt", "txnStmt", "dbStmt",
  "setStmt", "ddl", "dml", "fieldList", "colNameList", "field", "type",
  "valueList", "value", "condition", "optGroupClause", "GroupColList",
  "optHavingClause", "havingConditions", "optWhereClause", "whereClause",
  "col", "agg_type", "colList", "op", "expr", "setClauses", "setClause",
  "selector", "tableList", "opt_order_clause", "order_list", "order_item",
  "opt_asc_desc", "opt_limit_clause", "set_knob_type", "tbName", "colName", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-131)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-107)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      68,     2,     6,    11,    22,    21,   -20,   -20,     1,    49,
    -131,  -131,  -131,  -131,  -131,  -131,    38,  -131,    70,     3,
    -131,  -131,  -131,  -131,  -131,  -131,    59,   -20,   -20,  -131,
     -20,   -20,   -20,   -20,  -131,  -131,    52,  -131,  -131,    32,
      18,  -131,  -131,  -131,  -131,  -131,    15,  -131,  -131,    23,
      19,    79,    26,    62,    49,  -131,  -131,   -20,    35,    51,
    -131,    57,   105,   102,    66,    63,    69,   -33,   108,   -20,
      66,    66,   113,  -131,    66,    66,    66,    77,    91,  -131,
    -131,   -15,  -131,    64,  -131,    93,    75,    95,  -131,   -11,
    -131,   111,  -131,   -20,   -35,  -131,    83,   -23,  -131,   -17,
      86,  -131,  -131,  -131,  -131,  -131,  -131,   101,    65,    65,
      66,  -131,    86,   112,    66,   114,   -20,   104,   -20,   115,
      66,   -11,  -131,    66,  -131,    99,  -131,  -131,  -131,    66,
    -131,    13,  -131,    91,  -131,  -131,  -131,  -131,  -131,  -131,
      91,    91,  -131,  -131,    66,   103,    66,   136,   -20,  -131,
     152,   118,  -131,   115,  -131,   116,  -131,  -131,    86,  -131,
    -131,  -131,  -131,  -131,   121,  -131,    91,   141,   108,    91,
     157,   118,   109,  -131,    66,  -131,    91,   110,  -131,  -131,
     149,   162,   163,   157,  -131,  -131,  -131,   108,    91,   108,
     122,  -131,   163,  -131,  -131,    42,   117,  -131,  -131,  -131,
    -131,  -131,  -131,   108,  -131
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       5,     4,    12,    13,    14,    15,     0,     6,     0,     0,
      10,     7,    11,     8,     9,    17,     0,     0,     0,    16,
       0,     0,     0,     0,   106,    22,     0,   103,   104,   105,
       0,    73,    69,    70,    72,    71,   107,    87,    74,     0,
      88,     0,     0,    60,     0,     1,     2,     0,     0,     0,
      21,     0,     0,    55,     0,     3,     0,     0,     0,     0,
       0,     0,     0,    25,     0,     0,     0,     0,     0,    27,
     107,    55,    84,     0,    18,     0,     0,     0,    75,    55,
      89,    59,    65,     0,     0,    31,     0,     0,    33,     0,
       0,    43,    41,    42,    44,    82,    57,    56,     0,     0,
       0,    28,     0,    63,     0,    61,     0,     0,     0,    47,
       0,    55,    20,     0,    36,     0,    38,    35,    23,     0,
      24,     0,    39,     0,    80,    79,    81,    76,    77,    78,
       0,     0,    85,    86,     0,     0,     0,     0,     0,    90,
       0,    51,    64,    47,    32,     0,    34,    26,     0,    58,
      83,    45,    46,    68,    62,    66,     0,     0,     0,     0,
      94,    51,     0,    40,     0,    91,     0,    48,    49,    53,
      52,     0,   102,    94,    37,    67,    92,     0,     0,     0,
       0,    29,   102,    50,    54,   100,    93,    95,   101,    30,
      98,    99,    97,     0,    96
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -131,  -131,  -131,  -131,  -131,  -131,  -131,  -131,  -131,   119,
      61,  -131,  -131,   -92,  -130,    33,  -131,    14,  -131,   -68,
    -131,    -9,  -131,  -131,    78,   -73,  -131,    80,   134,    96,
       8,  -131,   -10,  -131,     0,  -131,    -5,   -60
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,    18,    19,    20,    21,    22,    23,    24,    94,    97,
      95,   127,   131,   105,   106,   151,   177,   170,   180,    79,
     107,   108,    49,    50,   140,   109,    81,    82,    51,    89,
     182,   196,   197,   202,   191,    40,    52,    53
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      48,    35,    36,   159,    83,    78,    25,    87,   132,    78,
      91,    92,    27,   111,    96,    98,    98,    30,   116,   117,
     143,   119,    58,    59,    46,    60,    61,    62,    63,    26,
     122,   123,    32,    28,    33,    85,   175,    34,    31,   179,
      37,    38,   128,   129,    39,    48,   186,    29,   130,   129,
      83,   110,    73,   153,   145,   118,   200,   201,   194,    88,
     152,    54,    86,    96,    90,    56,   173,   161,   162,   156,
      55,     1,    57,     2,    64,     3,    65,     4,   157,   158,
       5,    66,  -106,     6,   163,    68,   165,    67,    90,     7,
       8,     9,    69,    70,    41,    42,    43,    44,    45,    74,
      10,    11,    12,    13,    14,    15,    46,   124,   125,   126,
      16,   147,    71,   149,   185,    75,    77,    47,   134,   135,
     136,    76,    78,    80,    17,   -19,    93,   112,   137,   133,
      84,   160,   160,   148,   138,   139,    41,    42,    43,    44,
      45,   100,   114,   167,   101,   102,   103,   104,    46,   101,
     102,   103,   104,    41,    42,    43,    44,    45,   113,   178,
     115,   120,   144,   155,   146,    46,   150,   166,   164,   168,
     169,   174,   176,   181,   184,   172,   187,   188,   193,   189,
     195,   198,   190,   203,   154,   183,   171,   141,    72,   121,
     142,   192,   199,   204,   195,    99
};

static const yytype_uint8 yycheck[] =
{
       9,     6,     7,   133,    64,    20,     4,    67,   100,    20,
      70,    71,     6,    81,    74,    75,    76,     6,    29,    30,
     112,    89,    27,    28,    57,    30,    31,    32,    33,    27,
      65,    66,    10,    27,    13,    68,   166,    57,    27,   169,
      39,    40,    65,    66,    43,    54,   176,    41,    65,    66,
     110,    66,    57,   121,   114,    66,    14,    15,   188,    68,
     120,    23,    67,   123,    69,    62,   158,   140,   141,   129,
       0,     3,    13,     5,    22,     7,    44,     9,    65,    66,
      12,    63,    67,    15,   144,    66,   146,    64,    93,    21,
      22,    23,    13,    67,    45,    46,    47,    48,    49,    64,
      32,    33,    34,    35,    36,    37,    57,    24,    25,    26,
      42,   116,    50,   118,   174,    64,    11,    68,    53,    54,
      55,    64,    20,    57,    56,    62,    13,    63,    63,    28,
      61,   140,   141,    29,    69,    70,    45,    46,    47,    48,
      49,    64,    67,   148,    58,    59,    60,    61,    57,    58,
      59,    60,    61,    45,    46,    47,    48,    49,    65,   168,
      65,    50,    50,    64,    50,    57,    51,    31,    65,    17,
      52,    50,    31,    16,    65,    59,    66,    28,   187,    17,
     189,    59,    19,    66,   123,   171,   153,   109,    54,    93,
     110,   183,   192,   203,   203,    76
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,     5,     7,     9,    12,    15,    21,    22,    23,
      32,    33,    34,    35,    36,    37,    42,    56,    72,    73,
      74,    75,    76,    77,    78,     4,    27,     6,    27,    41,
       6,    27,    10,    13,    57,   107,   107,    39,    40,    43,
     106,    45,    46,    47,    48,    49,    57,    68,    92,    93,
      94,    99,   107,   108,    23,     0,    62,    13,   107,   107,
     107,   107,   107,   107,    22,    44,    63,    64,    66,    13,
      67,    50,    99,   107,    64,    64,    64,    11,    20,    90,
      57,    97,    98,   108,    61,    68,   107,   108,    92,   100,
     107,   108,   108,    13,    79,    81,   108,    80,   108,    80,
      64,    58,    59,    60,    61,    84,    85,    91,    92,    96,
      66,    90,    63,    65,    67,    65,    29,    30,    66,    90,
      50,   100,    65,    66,    24,    25,    26,    82,    65,    66,
      65,    83,    84,    28,    53,    54,    55,    63,    69,    70,
      95,    95,    98,    84,    50,   108,    50,   107,    29,   107,
      51,    86,   108,    90,    81,    64,   108,    65,    66,    85,
      92,    96,    96,   108,    65,   108,    31,   107,    17,    52,
      88,    86,    59,    84,    50,    85,    31,    87,    92,    85,
      89,    16,   101,    88,    65,   108,    85,    66,    28,    17,
      19,   105,   101,    92,    85,    92,   102,   103,    59,   105,
      14,    15,   104,    66,   103
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    71,    72,    72,    72,    72,    72,    73,    73,    73,
      73,    73,    74,    74,    74,    74,    74,    75,    76,    76,
      77,    77,    77,    77,    77,    77,    78,    78,    78,    78,
      78,    79,    79,    80,    80,    81,    82,    82,    82,    83,
      83,    84,    84,    84,    84,    85,    85,    86,    86,    87,
      87,    88,    88,    89,    89,    90,    90,    91,    91,    92,
      92,    92,    92,    92,    92,    92,    92,    92,    92,    93,
      93,    93,    93,    93,    94,    94,    95,    95,    95,    95,
      95,    95,    96,    96,    97,    97,    98,    99,    99,   100,
     100,   100,   100,   101,   101,   102,   102,   103,   104,   104,
     104,   105,   105,   106,   106,   106,   107,   108
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     3,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     2,     2,     4,     3,
       6,     3,     2,     6,     6,     4,     7,     4,     5,     9,
      10,     1,     3,     1,     3,     2,     1,     4,     1,     1,
       3,     1,     1,     1,     1,     3,     3,     0,     3,     1,
       3,     0,     2,     1,     3,     0,     2,     1,     3,     3,
       1,     4,     6,     4,     5,     3,     6,     8,     6,     1,
       1,     1,     1,     1,     1,     3,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     3,     3,     1,     1,     1,
       3,     5,     6,     3,     0,     1,     3,     2,     1,     1,
       0,     2,     0,     1,     1,     1,     1,     1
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
#line 81 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        parse_tree = (yyvsp[-1].sv_node);
        YYACCEPT;
    }
#line 1720 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 3: /* start: SET OUTPUT_FILE OFF  */
#line 87 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        auto knob_type = OutputFile;
        parse_tree = std::make_shared<SetStmt>(knob_type, false);
        YYACCEPT;
    }
#line 1730 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 4: /* start: HELP  */
#line 94 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        parse_tree = std::make_shared<Help>();
        YYACCEPT;
    }
#line 1739 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 5: /* start: EXIT  */
#line 99 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
#line 1748 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 6: /* start: T_EOF  */
#line 104 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
#line 1757 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 12: /* txnStmt: TXN_BEGIN  */
#line 120 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnBegin>();
    }
#line 1765 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 13: /* txnStmt: TXN_COMMIT  */
#line 124 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnCommit>();
    }
#line 1773 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 14: /* txnStmt: TXN_ABORT  */
#line 128 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnAbort>();
    }
#line 1781 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 15: /* txnStmt: TXN_ROLLBACK  */
#line 132 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnRollback>();
    }
#line 1789 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 16: /* txnStmt: CREATE STATIC_CHECKPOINT  */
#line 136 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateCheckpoint>();
    }
#line 1797 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 17: /* dbStmt: SHOW TABLES  */
#line 143 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowTables>();
    }
#line 1805 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 18: /* setStmt: SET set_knob_type '=' VALUE_BOOL  */
#line 150 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SetStmt>((yyvsp[-2].sv_setKnobType), (yyvsp[0].sv_bool));
    }
#line 1813 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 19: /* setStmt: SET OUTPUT_FILE OFF  */
#line 155 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        auto knob_type = OutputFile;
        (yyval.sv_node) = std::make_shared<SetStmt>(knob_type, false);
    }
#line 1822 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 20: /* ddl: CREATE TABLE tbName '(' fieldList ')'  */
#line 163 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateTable>((yyvsp[-3].sv_str), (yyvsp[-1].sv_fields));
    }
#line 1830 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 21: /* ddl: DROP TABLE tbName  */
#line 167 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropTable>((yyvsp[0].sv_str));
    }
#line 1838 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 22: /* ddl: DESC_ORDER tbName  */
#line 171 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DescTable>((yyvsp[0].sv_str));
    }
#line 1846 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 23: /* ddl: CREATE INDEX tbName '(' colNameList ')'  */
#line 175 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1854 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 24: /* ddl: DROP INDEX tbName '(' colNameList ')'  */
#line 179 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1862 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 25: /* ddl: SHOW INDEX FROM tbName  */
#line 183 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowIndex>((yyvsp[0].sv_str));
    }
#line 1870 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 26: /* dml: INSERT INTO tbName VALUES '(' valueList ')'  */
#line 190 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<InsertStmt>((yyvsp[-4].sv_str), (yyvsp[-1].sv_vals));
    }
#line 1878 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 27: /* dml: DELETE FROM tbName optWhereClause  */
#line 194 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DeleteStmt>((yyvsp[-1].sv_str), (yyvsp[0].sv_conds));
    }
#line 1886 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 28: /* dml: UPDATE tbName SET setClauses optWhereClause  */
#line 198 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<UpdateStmt>((yyvsp[-3].sv_str), (yyvsp[-1].sv_set_clauses), (yyvsp[0].sv_conds));
    }
#line 1894 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 29: /* dml: SELECT selector FROM tableList optWhereClause optGroupClause optHavingClause opt_order_clause opt_limit_clause  */
#line 202 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        auto select_stmt = std::make_shared<SelectStmt>((yyvsp[-7].sv_cols), (yyvsp[-5].sv_table_list).tables, (yyvsp[-4].sv_conds), (yyvsp[-3].sv_group_by_Clause), (yyvsp[-2].sv_having_clause), (yyvsp[-1].sv_orderby), (yyvsp[0].sv_int));
        select_stmt->jointree = (yyvsp[-5].sv_table_list).joins;
        select_stmt->table_aliases = (yyvsp[-5].sv_table_list).table_aliases;
        (yyval.sv_node) = select_stmt;
    }
#line 1905 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 30: /* dml: EXPLAIN SELECT selector FROM tableList optWhereClause optGroupClause optHavingClause opt_order_clause opt_limit_clause  */
#line 209 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        auto select_stmt = std::make_shared<SelectStmt>((yyvsp[-7].sv_cols), (yyvsp[-5].sv_table_list).tables, (yyvsp[-4].sv_conds), (yyvsp[-3].sv_group_by_Clause), (yyvsp[-2].sv_having_clause), (yyvsp[-1].sv_orderby), (yyvsp[0].sv_int));
        select_stmt->jointree = (yyvsp[-5].sv_table_list).joins;
        select_stmt->table_aliases = (yyvsp[-5].sv_table_list).table_aliases;
        (yyval.sv_node) = std::make_shared<ExplainStmt>(select_stmt);
    }
#line 1916 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 31: /* fieldList: field  */
#line 219 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_fields) = std::vector<std::shared_ptr<Field>>{(yyvsp[0].sv_field)};
    }
#line 1924 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 32: /* fieldList: fieldList ',' field  */
#line 223 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_fields).push_back((yyvsp[0].sv_field));
    }
#line 1932 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 33: /* colNameList: colName  */
#line 230 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_strs) = std::vector<std::string>{(yyvsp[0].sv_str)};
    }
#line 1940 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 34: /* colNameList: colNameList ',' colName  */
#line 234 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_strs).push_back((yyvsp[0].sv_str));
    }
#line 1948 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 35: /* field: colName type  */
#line 241 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_field) = std::make_shared<ColDef>((yyvsp[-1].sv_str), (yyvsp[0].sv_type_len));
    }
#line 1956 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 36: /* type: INT  */
#line 248 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_INT, sizeof(int));
    }
#line 1964 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 37: /* type: CHAR '(' VALUE_INT ')'  */
#line 252 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_STRING, (yyvsp[-1].sv_int));
    }
#line 1972 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 38: /* type: FLOAT  */
#line 256 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_FLOAT, sizeof(float));
    }
#line 1980 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 39: /* valueList: value  */
#line 263 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_vals) = std::vector<std::shared_ptr<Value>>{(yyvsp[0].sv_val)};
    }
#line 1988 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 40: /* valueList: valueList ',' value  */
#line 267 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_vals).push_back((yyvsp[0].sv_val));
    }
#line 1996 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 41: /* value: VALUE_INT  */
#line 274 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<IntLit>((yyvsp[0].sv_int));
    }
#line 2004 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 42: /* value: VALUE_FLOAT  */
#line 278 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<FloatLit>((yyvsp[0].sv_float));
    }
#line 2012 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 43: /* value: VALUE_STRING  */
#line 282 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<StringLit>((yyvsp[0].sv_str));
    }
#line 2020 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 44: /* value: VALUE_BOOL  */
#line 286 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<BoolLit>((yyvsp[0].sv_bool));
    }
#line 2028 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 45: /* condition: col op expr  */
#line 293 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_cond) = std::make_shared<BinaryExpr>((yyvsp[-2].sv_col), (yyvsp[-1].sv_comp_op), (yyvsp[0].sv_expr));
    }
#line 2036 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 46: /* condition: expr op expr  */
#line 297 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_cond) = std::make_shared<BinaryExpr>((yyvsp[-2].sv_expr), (yyvsp[-1].sv_comp_op), (yyvsp[0].sv_expr));
    }
#line 2044 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 47: /* optGroupClause: %empty  */
#line 303 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                  { (yyval.sv_group_by_Clause) = nullptr; }
#line 2050 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 48: /* optGroupClause: GROUP BY GroupColList  */
#line 306 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
       (yyval.sv_group_by_Clause) = std::make_shared<GroupByClause>((yyvsp[0].sv_cols));
    }
#line 2058 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 49: /* GroupColList: col  */
#line 313 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[0].sv_col)};
    }
#line 2066 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 50: /* GroupColList: GroupColList ',' col  */
#line 317 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_cols).push_back((yyvsp[0].sv_col));
    }
#line 2074 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 51: /* optHavingClause: %empty  */
#line 323 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                  { (yyval.sv_having_clause) = nullptr; }
#line 2080 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 52: /* optHavingClause: HAVING havingConditions  */
#line 326 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_having_clause) = std::make_shared<HavingClause>((yyvsp[0].sv_conds));
    }
#line 2088 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 53: /* havingConditions: condition  */
#line 333 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)};
    }
#line 2096 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 54: /* havingConditions: havingConditions AND condition  */
#line 338 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_conds).push_back((yyvsp[0].sv_cond));
    }
#line 2104 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 55: /* optWhereClause: %empty  */
#line 344 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2110 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 56: /* optWhereClause: WHERE whereClause  */
#line 346 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_conds) = (yyvsp[0].sv_conds);
    }
#line 2118 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 57: /* whereClause: condition  */
#line 353 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)};
    }
#line 2126 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 58: /* whereClause: whereClause AND condition  */
#line 357 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_conds).push_back((yyvsp[0].sv_cond));
    }
#line 2134 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 59: /* col: tbName '.' colName  */
#line 364 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 2142 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 60: /* col: colName  */
#line 368 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[0].sv_str));
    }
#line 2150 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 61: /* col: agg_type '(' colName ')'  */
#line 372 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-1].sv_str), (yyvsp[-3].sv_agg_type));
    }
#line 2158 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 62: /* col: agg_type '(' tbName '.' colName ')'  */
#line 376 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-1].sv_str), (yyvsp[-5].sv_agg_type));
    }
#line 2166 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 63: /* col: agg_type '(' '*' ')'  */
#line 380 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", "*", (yyvsp[-3].sv_agg_type));
    }
#line 2174 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 64: /* col: tbName '.' colName AS colName  */
#line 384 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-4].sv_str), (yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 2182 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 65: /* col: colName AS colName  */
#line 388 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 2190 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 66: /* col: agg_type '(' colName ')' AS colName  */
#line 392 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-3].sv_str), (yyvsp[-5].sv_agg_type), (yyvsp[0].sv_str));
    }
#line 2198 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 67: /* col: agg_type '(' tbName '.' colName ')' AS colName  */
#line 396 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-5].sv_str), (yyvsp[-3].sv_str), (yyvsp[-7].sv_agg_type), (yyvsp[0].sv_str));
    }
#line 2206 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 68: /* col: agg_type '(' '*' ')' AS colName  */
#line 400 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", "*", (yyvsp[-5].sv_agg_type), (yyvsp[0].sv_str));
    }
#line 2214 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 69: /* agg_type: SUM  */
#line 408 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::SUM;
    }
#line 2222 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 70: /* agg_type: COUNT  */
#line 412 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::COUNT;
    }
#line 2230 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 71: /* agg_type: MIN  */
#line 416 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::MIN;
    }
#line 2238 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 72: /* agg_type: MAX  */
#line 420 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::MAX;
    }
#line 2246 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 73: /* agg_type: AVG  */
#line 424 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_agg_type) = AggFuncType::AVG;
    }
#line 2254 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 74: /* colList: col  */
#line 432 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[0].sv_col)};
    }
#line 2262 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 75: /* colList: colList ',' col  */
#line 436 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_cols).push_back((yyvsp[0].sv_col));
    }
#line 2270 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 76: /* op: '='  */
#line 443 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_EQ;
    }
#line 2278 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 77: /* op: '<'  */
#line 447 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LT;
    }
#line 2286 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 78: /* op: '>'  */
#line 451 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GT;
    }
#line 2294 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 79: /* op: NEQ  */
#line 455 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_NE;
    }
#line 2302 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 80: /* op: LEQ  */
#line 459 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LE;
    }
#line 2310 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 81: /* op: GEQ  */
#line 463 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GE;
    }
#line 2318 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 82: /* expr: value  */
#line 470 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_val));
    }
#line 2326 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 83: /* expr: col  */
#line 474 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_col));
    }
#line 2334 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 84: /* setClauses: setClause  */
#line 481 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses) = std::vector<std::shared_ptr<SetClause>>{(yyvsp[0].sv_set_clause)};
    }
#line 2342 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 85: /* setClauses: setClauses ',' setClause  */
#line 485 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses).push_back((yyvsp[0].sv_set_clause));
    }
#line 2350 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 86: /* setClause: colName '=' value  */
#line 492 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-2].sv_str), (yyvsp[0].sv_val));
    }
#line 2358 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 87: /* selector: '*'  */
#line 499 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_cols) = {};
    }
#line 2366 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 88: /* selector: colList  */
#line 503 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_cols) = (yyvsp[0].sv_cols);
    }
#line 2374 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 89: /* tableList: tbName  */
#line 510 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = std::vector<std::string>{(yyvsp[0].sv_str)};
        (yyval.sv_table_list).joins = std::vector<std::shared_ptr<JoinExpr>>{};
        (yyval.sv_table_list).table_aliases = std::map<std::string, std::string>{};
    }
#line 2384 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 90: /* tableList: tableList ',' tbName  */
#line 516 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = (yyvsp[-2].sv_table_list).tables;
        (yyval.sv_table_list).tables.push_back((yyvsp[0].sv_str));
        (yyval.sv_table_list).joins = (yyvsp[-2].sv_table_list).joins;
        (yyval.sv_table_list).table_aliases = (yyvsp[-2].sv_table_list).table_aliases;
    }
#line 2395 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 91: /* tableList: tableList JOIN tbName ON condition  */
#line 523 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = (yyvsp[-4].sv_table_list).tables;
        (yyval.sv_table_list).tables.push_back((yyvsp[-2].sv_str));
        (yyval.sv_table_list).joins = (yyvsp[-4].sv_table_list).joins;
        (yyval.sv_table_list).joins.push_back(std::make_shared<JoinExpr>((yyvsp[-4].sv_table_list).tables.back(), (yyvsp[-2].sv_str), std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)}, INNER_JOIN));
        (yyval.sv_table_list).table_aliases = (yyvsp[-4].sv_table_list).table_aliases;
    }
#line 2407 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 92: /* tableList: tableList SEMI JOIN tbName ON condition  */
#line 531 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_table_list).tables = (yyvsp[-5].sv_table_list).tables;
        (yyval.sv_table_list).tables.push_back((yyvsp[-2].sv_str));
        (yyval.sv_table_list).joins = (yyvsp[-5].sv_table_list).joins;
        (yyval.sv_table_list).joins.push_back(std::make_shared<JoinExpr>((yyvsp[-5].sv_table_list).tables.back(), (yyvsp[-2].sv_str), std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)}, SEMI_JOIN));
        (yyval.sv_table_list).table_aliases = (yyvsp[-5].sv_table_list).table_aliases;
    }
#line 2419 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 93: /* opt_order_clause: ORDER BY order_list  */
#line 542 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    { 
        (yyval.sv_orderby) = std::make_shared<OrderBy>((yyvsp[0].sv_orderby_items)); 
    }
#line 2427 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 94: /* opt_order_clause: %empty  */
#line 545 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                      { (yyval.sv_orderby) = nullptr; }
#line 2433 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 95: /* order_list: order_item  */
#line 550 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_orderby_items) = std::vector<std::shared_ptr<OrderByItem>>{(yyvsp[0].sv_orderby_item)};
    }
#line 2441 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 96: /* order_list: order_list ',' order_item  */
#line 554 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_orderby_items).push_back((yyvsp[0].sv_orderby_item));
    }
#line 2449 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 97: /* order_item: col opt_asc_desc  */
#line 561 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    { 
        (yyval.sv_orderby_item) = std::make_shared<OrderByItem>((yyvsp[-1].sv_col), (yyvsp[0].sv_orderby_dir));
    }
#line 2457 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 98: /* opt_asc_desc: ASC  */
#line 567 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                 { (yyval.sv_orderby_dir) = OrderBy_ASC;     }
#line 2463 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 99: /* opt_asc_desc: DESC_ORDER  */
#line 568 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                  { (yyval.sv_orderby_dir) = OrderBy_DESC;    }
#line 2469 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 100: /* opt_asc_desc: %empty  */
#line 569 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
            { (yyval.sv_orderby_dir) = OrderBy_DEFAULT; }
#line 2475 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 101: /* opt_limit_clause: LIMIT VALUE_INT  */
#line 574 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
    {
        (yyval.sv_int) = (yyvsp[0].sv_int);
    }
#line 2483 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 102: /* opt_limit_clause: %empty  */
#line 577 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                    { (yyval.sv_int) = -1; }
#line 2489 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 103: /* set_knob_type: ENABLE_NESTLOOP  */
#line 581 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                    { (yyval.sv_setKnobType) = EnableNestLoop; }
#line 2495 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 104: /* set_knob_type: ENABLE_SORTMERGE  */
#line 582 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                         { (yyval.sv_setKnobType) = EnableSortMerge; }
#line 2501 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;

  case 105: /* set_knob_type: OUTPUT_FILE  */
#line 583 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"
                    { (yyval.sv_setKnobType) = OutputFile; }
#line 2507 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"
    break;


#line 2511 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.tab.cpp"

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

#line 589 "/home/wangze/caonimiaobi/db2025-amatilasdb/src/parser/yacc.y"

