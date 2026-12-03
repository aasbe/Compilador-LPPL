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
#line 5 "src/asin.y"

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "header.h"

static int esSimple(int tipo)
{
    return tipo == T_ENTERO || tipo == T_LOGICO;
}

/* La SIMB suministrada no contiene categoria. Los escalares con ref=-1
   son variables/parametros; las funciones referencian su dominio.
   Los arrays se distinguen antes por su tipo, pues ref apunta a otra tabla. */
static int esFuncion(SIMB simbolo)
{
    return esSimple(simbolo.t) && simbolo.ref >= 0;
}

static void errorNombre(int linea, const char *mensaje, const char *nombre)
{
    char texto[512];
    snprintf(texto, sizeof texto, "%s: '%s'", mensaje, nombre);
    errorSemantico(linea, texto);
}

static SIMB consulta(char *nombre, int linea)
{
    SIMB simbolo = obtTdS(nombre);
    if (simbolo.t == T_ERROR)
        errorNombre(linea, "Objeto no declarado", nombre);
    return simbolo;
}

static int registraFuncion(char *nombre, int tipo, int ref, int linea)
{
    if (insTdS(nombre, FUNCION, tipo, 0, -1, ref))
        return TRUE;

    errorNombre(linea, "Identificador de funcion repetido", nombre);

    /* cargaContexto(1) reserva una entrada que descargaContexto conserva.
       Si queda vacia tras un duplicado, la biblioteca busca sobre un nombre
       NULL y puede fallar. Se ocupa mediante la API con un marcador T_ERROR
       inaccesible desde MenosC. El nombre original sigue resolviendo a su
       declaracion anterior. No se modifica la biblioteca ni se accede
       directamente a sus tablas.
       Cada dominio nuevo proporciona una referencia distinta. */
    char texto[64];
    snprintf(texto, sizeof texto, "<funcion-erronea-%d>", ref);
    char *marcador = strdup(texto);
    if (marcador == NULL ||
        !insTdS(marcador, FUNCION, T_ERROR, 0, -1, ref)) {
        free(marcador);
        errorSemantico(linea, "No se puede recuperar la tabla tras la declaracion incorrecta");
        exit(EXIT_FAILURE);
    }
    return FALSE;
}

static void declaraVariable(char *nombre, int tipo, int ref, int talla, int linea)
{
    if (!insTdS(nombre, VARIABLE, tipo, niv, dvar, ref)) {
        errorNombre(linea, "Identificador de variable repetido", nombre);
        free(nombre);
    } else if (talla > INT_MAX - dvar) {
        errorSemantico(linea, "Tamano del segmento de variables fuera de rango");
    } else {
        dvar += talla;
    }
    /* insTdS conserva el nombre: no se libera si se ha insertado. */
}

static void exigeTipo(int tipo, int esperado, int linea, const char *mensaje)
{
    if (tipo != T_ERROR && tipo != esperado)
        errorSemantico(linea, mensaje);
}

static void exigeSimple(int tipo, int linea, const char *mensaje)
{
    if (tipo != T_ERROR && !esSimple(tipo))
        errorSemantico(linea, mensaje);
}

static int tipoOperacion(int izq, int der, int entrada, int salida,
                         int linea, const char *mensaje)
{
    if (izq == T_ERROR || der == T_ERROR)
        return T_ERROR;
    if (izq == entrada && der == entrada)
        return salida;
    errorSemantico(linea, mensaje);
    return T_ERROR;
}

static int tipoElemento(char *nombre, int indice, int linea, int lineaIndice)
{
    SIMB simbolo = consulta(nombre, linea);
    if (simbolo.t == T_ERROR)
        return T_ERROR;
    if (simbolo.t != T_ARRAY) {
        errorNombre(linea, "El objeto debe ser de tipo array", nombre);
        return T_ERROR;
    }
    if (indice == T_ERROR)
        return T_ERROR;
    if (indice != T_ENTERO) {
        errorSemantico(lineaIndice, "El indice del array debe ser entero");
        return T_ERROR;
    }
    return obtTdA(simbolo.ref).telem;
}

/* Ambos dominios se construyen de derecha a izquierda. Un argumento
   erroneo impide comparar el dominio para evitar diagnosticos en cascada. */
static PARAMETROS argumento(int tipo, PARAMETROS resto, int linea)
{
    PARAMETROS resultado;
    resultado.talla = resto.talla + TALLA_TIPO_SIMPLE;
    resultado.error = resto.error || !esSimple(tipo);
    exigeSimple(tipo, linea, "El parametro actual debe ser de tipo simple");
    resultado.ref = resultado.error ? -1 : insTdD(resto.ref, tipo);
    return resultado;
}

#line 198 "asin.tab.c"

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

#include "asin.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_ID_ = 3,                        /* ID_  */
  YYSYMBOL_CTE_ = 4,                       /* CTE_  */
  YYSYMBOL_INT_ = 5,                       /* INT_  */
  YYSYMBOL_BOOL_ = 6,                      /* BOOL_  */
  YYSYMBOL_TRUE_ = 7,                      /* TRUE_  */
  YYSYMBOL_FALSE_ = 8,                     /* FALSE_  */
  YYSYMBOL_RETURN_ = 9,                    /* RETURN_  */
  YYSYMBOL_READ_ = 10,                     /* READ_  */
  YYSYMBOL_PRINT_ = 11,                    /* PRINT_  */
  YYSYMBOL_IF_ = 12,                       /* IF_  */
  YYSYMBOL_ELSE_ = 13,                     /* ELSE_  */
  YYSYMBOL_FOR_ = 14,                      /* FOR_  */
  YYSYMBOL_SWITCH_ = 15,                   /* SWITCH_  */
  YYSYMBOL_LESS_ = 16,                     /* LESS_  */
  YYSYMBOL_EQUAL_ = 17,                    /* EQUAL_  */
  YYSYMBOL_GREATER_ = 18,                  /* GREATER_  */
  YYSYMBOL_AND_ = 19,                      /* AND_  */
  YYSYMBOL_OR_ = 20,                       /* OR_  */
  YYSYMBOL_IGUAL_ = 21,                    /* IGUAL_  */
  YYSYMBOL_DISTINTO_ = 22,                 /* DISTINTO_  */
  YYSYMBOL_MAYORIGUAL_ = 23,               /* MAYORIGUAL_  */
  YYSYMBOL_MENORIGUAL_ = 24,               /* MENORIGUAL_  */
  YYSYMBOL_MAYOR_ = 25,                    /* MAYOR_  */
  YYSYMBOL_MENOR_ = 26,                    /* MENOR_  */
  YYSYMBOL_ASIG_ = 27,                     /* ASIG_  */
  YYSYMBOL_MAS_ = 28,                      /* MAS_  */
  YYSYMBOL_MENOS_ = 29,                    /* MENOS_  */
  YYSYMBOL_POR_ = 30,                      /* POR_  */
  YYSYMBOL_DIV_ = 31,                      /* DIV_  */
  YYSYMBOL_NOT_ = 32,                      /* NOT_  */
  YYSYMBOL_APAR_ = 33,                     /* APAR_  */
  YYSYMBOL_CPAR_ = 34,                     /* CPAR_  */
  YYSYMBOL_ACORCH_ = 35,                   /* ACORCH_  */
  YYSYMBOL_CCORCH_ = 36,                   /* CCORCH_  */
  YYSYMBOL_ALLAVE_ = 37,                   /* ALLAVE_  */
  YYSYMBOL_CLLAVE_ = 38,                   /* CLLAVE_  */
  YYSYMBOL_PYC_ = 39,                      /* PYC_  */
  YYSYMBOL_COMA_ = 40,                     /* COMA_  */
  YYSYMBOL_YYACCEPT = 41,                  /* $accept  */
  YYSYMBOL_programa = 42,                  /* programa  */
  YYSYMBOL_43_1 = 43,                      /* $@1  */
  YYSYMBOL_listDecla = 44,                 /* listDecla  */
  YYSYMBOL_decla = 45,                     /* decla  */
  YYSYMBOL_declaVar = 46,                  /* declaVar  */
  YYSYMBOL_constante = 47,                 /* constante  */
  YYSYMBOL_tipoSimp = 48,                  /* tipoSimp  */
  YYSYMBOL_declaFunc = 49,                 /* declaFunc  */
  YYSYMBOL_50_2 = 50,                      /* @2  */
  YYSYMBOL_51_3 = 51,                      /* @3  */
  YYSYMBOL_paramForm = 52,                 /* paramForm  */
  YYSYMBOL_listParamForm = 53,             /* listParamForm  */
  YYSYMBOL_bloque = 54,                    /* bloque  */
  YYSYMBOL_declaVarLocal = 55,             /* declaVarLocal  */
  YYSYMBOL_listInst = 56,                  /* listInst  */
  YYSYMBOL_inst = 57,                      /* inst  */
  YYSYMBOL_instSwitch = 58,                /* instSwitch  */
  YYSYMBOL_Less = 59,                      /* Less  */
  YYSYMBOL_Equal = 60,                     /* Equal  */
  YYSYMBOL_Greater = 61,                   /* Greater  */
  YYSYMBOL_instExpre = 62,                 /* instExpre  */
  YYSYMBOL_instEntSal = 63,                /* instEntSal  */
  YYSYMBOL_instSelec = 64,                 /* instSelec  */
  YYSYMBOL_instIter = 65,                  /* instIter  */
  YYSYMBOL_expreOP = 66,                   /* expreOP  */
  YYSYMBOL_expre = 67,                     /* expre  */
  YYSYMBOL_expreLogic = 68,                /* expreLogic  */
  YYSYMBOL_expreIgual = 69,                /* expreIgual  */
  YYSYMBOL_expreRel = 70,                  /* expreRel  */
  YYSYMBOL_expreAd = 71,                   /* expreAd  */
  YYSYMBOL_expreMul = 72,                  /* expreMul  */
  YYSYMBOL_expreUna = 73,                  /* expreUna  */
  YYSYMBOL_expreSufi = 74,                 /* expreSufi  */
  YYSYMBOL_paramAct = 75,                  /* paramAct  */
  YYSYMBOL_listParamAct = 76,              /* listParamAct  */
  YYSYMBOL_opLogic = 77,                   /* opLogic  */
  YYSYMBOL_opIgual = 78,                   /* opIgual  */
  YYSYMBOL_opRel = 79,                     /* opRel  */
  YYSYMBOL_opAd = 80,                      /* opAd  */
  YYSYMBOL_opMul = 81,                     /* opMul  */
  YYSYMBOL_opUna = 82                      /* opUna  */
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

#if !defined yyoverflow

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
#endif /* !defined yyoverflow */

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
#define YYFINAL  3
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   165

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  41
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  42
/* YYNRULES -- Number of rules.  */
#define YYNRULES  84
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  154

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   295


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
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   159,   159,   159,   169,   170,   173,   174,   177,   179,
     185,   198,   199,   200,   203,   204,   208,   215,   207,   236,
     238,   241,   252,   265,   268,   268,   269,   269,   271,   272,
     272,   272,   272,   272,   275,   284,   285,   286,   288,   290,
     293,   301,   305,   309,   313,   314,   318,   319,   335,   349,
     350,   355,   356,   368,   369,   374,   375,   380,   381,   386,
     387,   399,   400,   401,   411,   416,   434,   436,   439,   444,
     447,   447,   448,   448,   449,   449,   449,   449,   450,   450,
     451,   451,   453,   454,   455
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "ID_", "CTE_", "INT_",
  "BOOL_", "TRUE_", "FALSE_", "RETURN_", "READ_", "PRINT_", "IF_", "ELSE_",
  "FOR_", "SWITCH_", "LESS_", "EQUAL_", "GREATER_", "AND_", "OR_",
  "IGUAL_", "DISTINTO_", "MAYORIGUAL_", "MENORIGUAL_", "MAYOR_", "MENOR_",
  "ASIG_", "MAS_", "MENOS_", "POR_", "DIV_", "NOT_", "APAR_", "CPAR_",
  "ACORCH_", "CCORCH_", "ALLAVE_", "CLLAVE_", "PYC_", "COMA_", "$accept",
  "programa", "$@1", "listDecla", "decla", "declaVar", "constante",
  "tipoSimp", "declaFunc", "@2", "@3", "paramForm", "listParamForm",
  "bloque", "declaVarLocal", "listInst", "inst", "instSwitch", "Less",
  "Equal", "Greater", "instExpre", "instEntSal", "instSelec", "instIter",
  "expreOP", "expre", "expreLogic", "expreIgual", "expreRel", "expreAd",
  "expreMul", "expreUna", "expreSufi", "paramAct", "listParamAct",
  "opLogic", "opIgual", "opRel", "opAd", "opMul", "opUna", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-68)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     -68,     3,    21,   -68,   -68,   -68,    21,   -68,   -68,     4,
     -68,   -68,   -14,    -3,     6,   -68,   -19,   -68,   -68,   -68,
     -15,    -4,    21,   -68,    15,    54,    30,   -68,   -68,    31,
     -68,    21,    45,   -68,   -68,   -68,    21,   -68,    65,     8,
     -14,    11,    48,    52,    62,    66,    73,    95,   -68,   -68,
     -68,    48,   -68,   -68,   -68,   -68,   -68,   -68,   -68,   -68,
     -68,    72,    23,    28,    49,    32,    59,   -68,   -68,   106,
      48,    48,    48,    76,   109,    48,    48,    48,    79,    84,
      55,   -68,   -68,   -68,   106,   -68,   -68,   106,   -68,   -68,
     -68,   -68,   106,   -68,   -68,   106,   -68,   -68,   106,   -27,
     -68,   -68,    80,    89,   -68,    88,    90,    97,   103,   107,
     101,   -68,   111,   -68,   -68,    28,    49,    32,    59,   -68,
      48,    48,   -68,   116,   -68,   105,   108,    93,    48,    93,
     128,   110,   -68,    48,   -68,   -68,   135,   112,   -68,    93,
     131,   -68,   -68,    93,    48,   -68,    93,   114,   -68,   119,
     -68,   -68,    93,   -68
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       2,     0,     0,     1,    14,    15,     3,     4,     6,     0,
       7,     5,    16,     0,     0,     8,     0,    11,    12,    13,
       0,     0,    19,     9,     0,     0,     0,    20,    10,    21,
      17,     0,     0,    22,    24,    18,    26,    25,     0,     0,
       0,    63,     0,     0,     0,     0,     0,     0,    82,    83,
      84,     0,    26,    39,    61,    27,    33,    29,    30,    31,
      32,     0,    46,    49,    51,    53,    55,    57,    59,     0,
       0,    66,     0,     0,     0,     0,     0,    44,     0,     0,
       0,    38,    70,    71,     0,    72,    73,     0,    76,    77,
      74,    75,     0,    78,    79,     0,    80,    81,     0,    63,
      60,    47,    68,     0,    67,     0,     0,     0,     0,     0,
       0,    45,     0,    62,    28,    50,    52,    54,    56,    58,
       0,     0,    65,    64,    23,     0,     0,     0,     0,     0,
       0,     0,    69,     0,    40,    41,     0,     0,    35,     0,
       0,    64,    48,     0,    44,    36,     0,     0,    42,     0,
      37,    34,     0,    43
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
     -68,   -68,   -68,   -68,   144,   118,   142,    17,   -68,   -68,
     -68,   -68,   125,   -68,   -68,   113,   -10,   -68,   -68,   -68,
     -68,   -68,   -68,   -68,   -68,    13,   -42,   -68,    74,    75,
      67,    68,   -67,   -68,   -68,    39,   -68,   -68,   -68,   -68,
     -68,   -68
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,     1,     2,     6,     7,     8,    54,     9,    10,    16,
      32,    26,    27,    35,    36,    39,    55,    56,   130,   140,
     147,    57,    58,    59,    60,   110,    61,    62,    63,    64,
      65,    66,    67,    68,   103,   104,    84,    87,    92,    95,
      98,    69
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_uint8 yytable[] =
{
      73,    17,   100,     3,    18,    19,    71,    12,   120,    79,
      21,    41,    17,    13,    22,    18,    19,    42,    43,    44,
      45,    14,    46,    47,    23,    15,     4,     5,   101,   102,
     105,   119,    24,   108,   109,   111,    48,    49,    70,    25,
      50,    51,    82,    83,    71,    52,    72,    53,    25,    85,
      86,    41,    17,    38,    28,    18,    19,    29,    41,    17,
      93,    94,    18,    19,    30,    43,    44,    45,    40,    46,
      47,    31,    88,    89,    90,    91,    48,    49,   131,   102,
      50,    51,    34,    48,    49,    74,   137,    50,    51,    96,
      97,   142,    52,   114,    53,    75,    41,    17,    78,    76,
      18,    19,   111,    43,    44,    45,    77,    46,    47,    99,
      17,    81,   107,    18,    19,   106,   112,   136,   113,   138,
     121,    48,    49,   122,   123,    50,    51,   129,   124,   145,
      52,   125,    53,   148,    48,    49,   150,   126,    50,    51,
     128,   127,   153,   133,   134,   139,   141,   135,   143,   146,
      11,   144,   151,   152,    37,    20,    33,   149,   115,   117,
     132,     0,   116,   118,     0,    80
};

static const yytype_int16 yycheck[] =
{
      42,     4,    69,     0,     7,     8,    33,     3,    35,    51,
       4,     3,     4,    27,    33,     7,     8,     9,    10,    11,
      12,    35,    14,    15,    39,    39,     5,     6,    70,    71,
      72,    98,    36,    75,    76,    77,    28,    29,    27,    22,
      32,    33,    19,    20,    33,    37,    35,    39,    31,    21,
      22,     3,     4,    36,    39,     7,     8,     3,     3,     4,
      28,    29,     7,     8,    34,    10,    11,    12,     3,    14,
      15,    40,    23,    24,    25,    26,    28,    29,   120,   121,
      32,    33,    37,    28,    29,    33,   128,    32,    33,    30,
      31,   133,    37,    38,    39,    33,     3,     4,     3,    33,
       7,     8,   144,    10,    11,    12,    33,    14,    15,     3,
       4,    39,     3,     7,     8,    39,    37,   127,    34,   129,
      40,    28,    29,    34,    36,    32,    33,    16,    38,   139,
      37,    34,    39,   143,    28,    29,   146,    34,    32,    33,
      39,    34,   152,    27,    39,    17,    36,    39,    13,    18,
       6,    39,    38,    34,    36,    13,    31,   144,    84,    92,
     121,    -1,    87,    95,    -1,    52
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,    42,    43,     0,     5,     6,    44,    45,    46,    48,
      49,    45,     3,    27,    35,    39,    50,     4,     7,     8,
      47,     4,    33,    39,    36,    48,    52,    53,    39,     3,
      34,    40,    51,    53,    37,    54,    55,    46,    48,    56,
       3,     3,     9,    10,    11,    12,    14,    15,    28,    29,
      32,    33,    37,    39,    47,    57,    58,    62,    63,    64,
      65,    67,    68,    69,    70,    71,    72,    73,    74,    82,
      27,    33,    35,    67,    33,    33,    33,    33,     3,    67,
      56,    39,    19,    20,    77,    21,    22,    78,    23,    24,
      25,    26,    79,    28,    29,    80,    30,    31,    81,     3,
      73,    67,    67,    75,    76,    67,    39,     3,    67,    67,
      66,    67,    37,    34,    38,    69,    70,    71,    72,    73,
      35,    40,    34,    36,    38,    34,    34,    34,    39,    16,
      59,    67,    76,    27,    39,    39,    57,    67,    57,    17,
      60,    36,    67,    13,    39,    57,    18,    61,    57,    66,
      57,    38,    34,    57
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    41,    43,    42,    44,    44,    45,    45,    46,    46,
      46,    47,    47,    47,    48,    48,    50,    51,    49,    52,
      52,    53,    53,    54,    55,    55,    56,    56,    57,    57,
      57,    57,    57,    57,    58,    59,    60,    61,    62,    62,
      63,    63,    64,    65,    66,    66,    67,    67,    67,    68,
      68,    69,    69,    70,    70,    71,    71,    72,    72,    73,
      73,    74,    74,    74,    74,    74,    75,    75,    76,    76,
      77,    77,    78,    78,    79,    79,    79,    79,    80,    80,
      81,    81,    82,    82,    82
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     2,     1,     2,     1,     1,     3,     5,
       6,     1,     1,     1,     1,     1,     0,     0,     8,     0,
       1,     2,     4,     7,     0,     2,     0,     2,     3,     1,
       1,     1,     1,     1,     7,     2,     2,     2,     2,     1,
       5,     5,     7,     9,     0,     1,     1,     3,     6,     1,
       3,     1,     3,     1,     3,     1,     3,     1,     3,     1,
       2,     1,     3,     1,     4,     4,     0,     1,     1,     3,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1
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
  switch (yykind)
    {
    case YYSYMBOL_ID_: /* ID_  */
#line 155 "src/asin.y"
            { free(((*yyvaluep).ident)); }
#line 1208 "asin.tab.c"
        break;

      default:
        break;
    }
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Location data for the lookahead symbol.  */
YYLTYPE yylloc
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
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
  case 2: /* $@1: %empty  */
#line 159 "src/asin.y"
      { niv = 0; dvar = 0; cargaContexto(niv); }
#line 1503 "asin.tab.c"
    break;

  case 3: /* programa: $@1 listDecla  */
#line 161 "src/asin.y"
      {
          if ((yyvsp[0].cent) == 0)
              errorSemantico((yylsp[0]).last_line, "El programa no tiene funcion main");
          else if ((yyvsp[0].cent) > 1)
              errorSemantico((yylsp[0]).last_line, "El programa tiene mas de una funcion main");
      }
#line 1514 "asin.tab.c"
    break;

  case 4: /* listDecla: decla  */
#line 169 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].cent); }
#line 1520 "asin.tab.c"
    break;

  case 5: /* listDecla: listDecla decla  */
#line 170 "src/asin.y"
                            { (yyval.cent) = (yyvsp[-1].cent) + (yyvsp[0].cent); }
#line 1526 "asin.tab.c"
    break;

  case 6: /* decla: declaVar  */
#line 173 "src/asin.y"
                            { (yyval.cent) = 0; }
#line 1532 "asin.tab.c"
    break;

  case 7: /* decla: declaFunc  */
#line 174 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].cent); }
#line 1538 "asin.tab.c"
    break;

  case 8: /* declaVar: tipoSimp ID_ PYC_  */
#line 178 "src/asin.y"
      { declaraVariable((yyvsp[-1].ident), (yyvsp[-2].cent), -1, TALLA_TIPO_SIMPLE, (yylsp[-1]).first_line); }
#line 1544 "asin.tab.c"
    break;

  case 9: /* declaVar: tipoSimp ID_ ASIG_ constante PYC_  */
#line 180 "src/asin.y"
      {
          if ((yyvsp[-4].cent) != (yyvsp[-1].constante).tipo)
              errorSemantico((yylsp[-3]).first_line, "Error de tipos en la inicializacion de la variable");
          declaraVariable((yyvsp[-3].ident), (yyvsp[-4].cent), -1, TALLA_TIPO_SIMPLE, (yylsp[-3]).first_line);
      }
#line 1554 "asin.tab.c"
    break;

  case 10: /* declaVar: tipoSimp ID_ ACORCH_ CTE_ CCORCH_ PYC_  */
#line 186 "src/asin.y"
      {
          int elementos = (yyvsp[-2].cent);
          if (elementos <= 0) {
              errorSemantico((yylsp[-2]).first_line, "Talla inapropiada del array: debe ser positiva");
              elementos = 0;
          }
          int ref = insTdA((yyvsp[-5].cent), elementos);
          declaraVariable((yyvsp[-4].ident), T_ARRAY, ref, elementos * TALLA_TIPO_SIMPLE,
                          (yylsp[-4]).first_line);
      }
#line 1569 "asin.tab.c"
    break;

  case 11: /* constante: CTE_  */
#line 198 "src/asin.y"
               { (yyval.constante).tipo = T_ENTERO; (yyval.constante).valor = (yyvsp[0].cent); }
#line 1575 "asin.tab.c"
    break;

  case 12: /* constante: TRUE_  */
#line 199 "src/asin.y"
               { (yyval.constante).tipo = T_LOGICO; (yyval.constante).valor = 1; }
#line 1581 "asin.tab.c"
    break;

  case 13: /* constante: FALSE_  */
#line 200 "src/asin.y"
               { (yyval.constante).tipo = T_LOGICO; (yyval.constante).valor = 0; }
#line 1587 "asin.tab.c"
    break;

  case 14: /* tipoSimp: INT_  */
#line 203 "src/asin.y"
               { (yyval.cent) = T_ENTERO; }
#line 1593 "asin.tab.c"
    break;

  case 15: /* tipoSimp: BOOL_  */
#line 204 "src/asin.y"
               { (yyval.cent) = T_LOGICO; }
#line 1599 "asin.tab.c"
    break;

  case 16: /* @2: %empty  */
#line 208 "src/asin.y"
      {
          (yyval.cent) = dvar;
          niv = 1;
          cargaContexto(niv);
          dvar = 0;
      }
#line 1610 "asin.tab.c"
    break;

  case 17: /* @3: %empty  */
#line 215 "src/asin.y"
      {
          /* La cabecera debe ser visible durante el cuerpo: recursividad. */
          (yyval.cent) = registraFuncion((yyvsp[-4].ident), (yyvsp[-5].cent), (yyvsp[-1].parametros).ref, (yylsp[-4]).first_line);
      }
#line 1619 "asin.tab.c"
    break;

  case 18: /* declaFunc: tipoSimp ID_ @2 APAR_ paramForm CPAR_ @3 bloque  */
#line 220 "src/asin.y"
      {
          if (!(yyvsp[-1].cent))
              errorSemantico((yyvsp[0].retorno).linea, "Declaracion de funcion incorrecta al comprobar el return");
          else if ((yyvsp[0].retorno).tipo != T_ERROR && (yyvsp[0].retorno).tipo != (yyvsp[-7].cent))
              errorSemantico((yyvsp[0].retorno).linea, "Error de tipos en el return de la funcion");
          if (verTdS)
              mostrarTdS();
          descargaContexto(niv);
          niv = 0;
          dvar = (yyvsp[-5].cent);
          (yyval.cent) = strcmp((yyvsp[-6].ident), "main") == 0;
          if (!(yyvsp[-1].cent))
              free((yyvsp[-6].ident));
      }
#line 1638 "asin.tab.c"
    break;

  case 19: /* paramForm: %empty  */
#line 237 "src/asin.y"
      { (yyval.parametros).ref = insTdD(-1, T_VACIO); (yyval.parametros).talla = 0; (yyval.parametros).error = FALSE; }
#line 1644 "asin.tab.c"
    break;

  case 20: /* paramForm: listParamForm  */
#line 238 "src/asin.y"
                            { (yyval.parametros) = (yyvsp[0].parametros); }
#line 1650 "asin.tab.c"
    break;

  case 21: /* listParamForm: tipoSimp ID_  */
#line 242 "src/asin.y"
      {
          (yyval.parametros).ref = insTdD(-1, (yyvsp[-1].cent));
          (yyval.parametros).talla = TALLA_TIPO_SIMPLE;
          (yyval.parametros).error = FALSE;
          if (!insTdS((yyvsp[0].ident), PARAMETRO, (yyvsp[-1].cent), niv,
                      -(TALLA_SEGENLACES + (yyval.parametros).talla), -1)) {
              errorNombre((yylsp[0]).first_line, "Identificador de parametro repetido", (yyvsp[0].ident));
              free((yyvsp[0].ident));
          }
      }
#line 1665 "asin.tab.c"
    break;

  case 22: /* listParamForm: tipoSimp ID_ COMA_ listParamForm  */
#line 253 "src/asin.y"
      {
          (yyval.parametros).ref = insTdD((yyvsp[0].parametros).ref, (yyvsp[-3].cent));
          (yyval.parametros).talla = (yyvsp[0].parametros).talla + TALLA_TIPO_SIMPLE;
          (yyval.parametros).error = FALSE;
          if (!insTdS((yyvsp[-2].ident), PARAMETRO, (yyvsp[-3].cent), niv,
                      -(TALLA_SEGENLACES + (yyval.parametros).talla), -1)) {
              errorNombre((yylsp[-2]).first_line, "Identificador de parametro repetido", (yyvsp[-2].ident));
              free((yyvsp[-2].ident));
          }
      }
#line 1680 "asin.tab.c"
    break;

  case 23: /* bloque: ALLAVE_ declaVarLocal listInst RETURN_ expre PYC_ CLLAVE_  */
#line 266 "src/asin.y"
      { (yyval.retorno).tipo = (yyvsp[-2].cent); (yyval.retorno).linea = (yylsp[-3]).first_line; }
#line 1686 "asin.tab.c"
    break;

  case 34: /* instSwitch: SWITCH_ ID_ ALLAVE_ Less Equal Greater CLLAVE_  */
#line 276 "src/asin.y"
      {
          SIMB simbolo = consulta((yyvsp[-5].ident), (yylsp[-5]).first_line);
          if (simbolo.t != T_ERROR &&
              (simbolo.t != T_ENTERO || esFuncion(simbolo)))
              errorSemantico((yylsp[-5]).first_line, "El identificador del SWITCH debe ser una variable entera");
          free((yyvsp[-5].ident));
      }
#line 1698 "asin.tab.c"
    break;

  case 38: /* instExpre: expre PYC_  */
#line 289 "src/asin.y"
      { exigeSimple((yyvsp[-1].cent), (yylsp[-1]).first_line, "La expresion debe ser de tipo simple"); }
#line 1704 "asin.tab.c"
    break;

  case 40: /* instEntSal: READ_ APAR_ ID_ CPAR_ PYC_  */
#line 294 "src/asin.y"
      {
          SIMB simbolo = consulta((yyvsp[-2].ident), (yylsp[-2]).first_line);
          if (simbolo.t != T_ERROR &&
              (simbolo.t != T_ENTERO || esFuncion(simbolo)))
              errorSemantico((yylsp[-2]).first_line, "El argumento del read debe ser una variable entera");
          free((yyvsp[-2].ident));
      }
#line 1716 "asin.tab.c"
    break;

  case 41: /* instEntSal: PRINT_ APAR_ expre CPAR_ PYC_  */
#line 302 "src/asin.y"
      { exigeTipo((yyvsp[-2].cent), T_ENTERO, (yylsp[-2]).first_line, "La expresion del print debe ser entera"); }
#line 1722 "asin.tab.c"
    break;

  case 42: /* instSelec: IF_ APAR_ expre CPAR_ inst ELSE_ inst  */
#line 306 "src/asin.y"
      { exigeTipo((yyvsp[-4].cent), T_LOGICO, (yylsp[-4]).first_line, "La expresion del if debe ser logica"); }
#line 1728 "asin.tab.c"
    break;

  case 43: /* instIter: FOR_ APAR_ expreOP PYC_ expre PYC_ expreOP CPAR_ inst  */
#line 310 "src/asin.y"
      { exigeTipo((yyvsp[-4].cent), T_LOGICO, (yylsp[-4]).first_line, "La expresion del for debe ser logica"); }
#line 1734 "asin.tab.c"
    break;

  case 45: /* expreOP: expre  */
#line 315 "src/asin.y"
      { exigeSimple((yyvsp[0].cent), (yylsp[0]).first_line, "La expresion opcional del for debe ser de tipo simple"); }
#line 1740 "asin.tab.c"
    break;

  case 46: /* expre: expreLogic  */
#line 318 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].cent); }
#line 1746 "asin.tab.c"
    break;

  case 47: /* expre: ID_ ASIG_ expre  */
#line 320 "src/asin.y"
      {
          SIMB simbolo = consulta((yyvsp[-2].ident), (yylsp[-2]).first_line);
          (yyval.cent) = T_ERROR;
          if (simbolo.t != T_ERROR) {
              if (!esSimple(simbolo.t) || esFuncion(simbolo))
                  errorSemantico((yylsp[-2]).first_line, "El destino de la asignacion debe ser una variable simple");
              else if ((yyvsp[0].cent) != T_ERROR) {
                  if (simbolo.t != (yyvsp[0].cent))
                      errorSemantico((yylsp[-2]).first_line, "Error de tipos en la asignacion");
                  else
                      (yyval.cent) = simbolo.t;
              }
          }
          free((yyvsp[-2].ident));
      }
#line 1766 "asin.tab.c"
    break;

  case 48: /* expre: ID_ ACORCH_ expre CCORCH_ ASIG_ expre  */
#line 336 "src/asin.y"
      {
          int tipo = tipoElemento((yyvsp[-5].ident), (yyvsp[-3].cent), (yylsp[-5]).first_line, (yylsp[-3]).first_line);
          (yyval.cent) = T_ERROR;
          if (tipo != T_ERROR && (yyvsp[0].cent) != T_ERROR) {
              if (tipo != (yyvsp[0].cent))
                  errorSemantico((yylsp[-5]).first_line, "Error de tipos en la asignacion a un array");
              else
                  (yyval.cent) = tipo;
          }
          free((yyvsp[-5].ident));
      }
#line 1782 "asin.tab.c"
    break;

  case 49: /* expreLogic: expreIgual  */
#line 349 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].cent); }
#line 1788 "asin.tab.c"
    break;

  case 50: /* expreLogic: expreLogic opLogic expreIgual  */
#line 351 "src/asin.y"
      { (yyval.cent) = tipoOperacion((yyvsp[-2].cent), (yyvsp[0].cent), T_LOGICO, T_LOGICO, (yylsp[-1]).first_line,
                           "Error de tipos en la expresion logica"); }
#line 1795 "asin.tab.c"
    break;

  case 51: /* expreIgual: expreRel  */
#line 355 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].cent); }
#line 1801 "asin.tab.c"
    break;

  case 52: /* expreIgual: expreIgual opIgual expreRel  */
#line 357 "src/asin.y"
      {
          (yyval.cent) = T_ERROR;
          if ((yyvsp[-2].cent) != T_ERROR && (yyvsp[0].cent) != T_ERROR) {
              if (esSimple((yyvsp[-2].cent)) && (yyvsp[-2].cent) == (yyvsp[0].cent))
                  (yyval.cent) = T_LOGICO;
              else
                  errorSemantico((yylsp[-1]).first_line, "Error de tipos en la expresion de igualdad");
          }
      }
#line 1815 "asin.tab.c"
    break;

  case 53: /* expreRel: expreAd  */
#line 368 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].cent); }
#line 1821 "asin.tab.c"
    break;

  case 54: /* expreRel: expreRel opRel expreAd  */
#line 370 "src/asin.y"
      { (yyval.cent) = tipoOperacion((yyvsp[-2].cent), (yyvsp[0].cent), T_ENTERO, T_LOGICO, (yylsp[-1]).first_line,
                           "Error de tipos en la expresion relacional"); }
#line 1828 "asin.tab.c"
    break;

  case 55: /* expreAd: expreMul  */
#line 374 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].cent); }
#line 1834 "asin.tab.c"
    break;

  case 56: /* expreAd: expreAd opAd expreMul  */
#line 376 "src/asin.y"
      { (yyval.cent) = tipoOperacion((yyvsp[-2].cent), (yyvsp[0].cent), T_ENTERO, T_ENTERO, (yylsp[-1]).first_line,
                           "Error de tipos en la expresion aditiva"); }
#line 1841 "asin.tab.c"
    break;

  case 57: /* expreMul: expreUna  */
#line 380 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].cent); }
#line 1847 "asin.tab.c"
    break;

  case 58: /* expreMul: expreMul opMul expreUna  */
#line 382 "src/asin.y"
      { (yyval.cent) = tipoOperacion((yyvsp[-2].cent), (yyvsp[0].cent), T_ENTERO, T_ENTERO, (yylsp[-1]).first_line,
                           "Error de tipos en la expresion multiplicativa"); }
#line 1854 "asin.tab.c"
    break;

  case 59: /* expreUna: expreSufi  */
#line 386 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].cent); }
#line 1860 "asin.tab.c"
    break;

  case 60: /* expreUna: opUna expreUna  */
#line 388 "src/asin.y"
      {
          (yyval.cent) = T_ERROR;
          if ((yyvsp[0].cent) != T_ERROR) {
              if ((yyvsp[-1].cent) == (yyvsp[0].cent))
                  (yyval.cent) = (yyvsp[0].cent);
              else
                  errorSemantico((yylsp[-1]).first_line, "Error de tipos en la expresion unaria");
          }
      }
#line 1874 "asin.tab.c"
    break;

  case 61: /* expreSufi: constante  */
#line 399 "src/asin.y"
                            { (yyval.cent) = (yyvsp[0].constante).tipo; }
#line 1880 "asin.tab.c"
    break;

  case 62: /* expreSufi: APAR_ expre CPAR_  */
#line 400 "src/asin.y"
                             { (yyval.cent) = (yyvsp[-1].cent); }
#line 1886 "asin.tab.c"
    break;

  case 63: /* expreSufi: ID_  */
#line 402 "src/asin.y"
      {
          SIMB simbolo = consulta((yyvsp[0].ident), (yylsp[0]).first_line);
          (yyval.cent) = simbolo.t;
          if (esFuncion(simbolo)) {
              errorNombre((yylsp[0]).first_line, "La funcion debe utilizarse mediante una llamada", (yyvsp[0].ident));
              (yyval.cent) = T_ERROR;
          }
          free((yyvsp[0].ident));
      }
#line 1900 "asin.tab.c"
    break;

  case 64: /* expreSufi: ID_ ACORCH_ expre CCORCH_  */
#line 412 "src/asin.y"
      {
          (yyval.cent) = tipoElemento((yyvsp[-3].ident), (yyvsp[-1].cent), (yylsp[-3]).first_line, (yylsp[-1]).first_line);
          free((yyvsp[-3].ident));
      }
#line 1909 "asin.tab.c"
    break;

  case 65: /* expreSufi: ID_ APAR_ paramAct CPAR_  */
#line 417 "src/asin.y"
      {
          SIMB simbolo = consulta((yyvsp[-3].ident), (yylsp[-3]).first_line);
          (yyval.cent) = T_ERROR;
          if (simbolo.t != T_ERROR) {
              if (!esFuncion(simbolo))
                  errorNombre((yylsp[-3]).first_line, "El objeto llamado no es una funcion", (yyvsp[-3].ident));
              else if (!(yyvsp[-1].parametros).error) {
                  if (!cmpDom(simbolo.ref, (yyvsp[-1].parametros).ref))
                      errorSemantico((yylsp[-3]).first_line, "El dominio de los parametros actuales no coincide con el de la funcion");
                  else
                      (yyval.cent) = simbolo.t;
              }
          }
          free((yyvsp[-3].ident));
      }
#line 1929 "asin.tab.c"
    break;

  case 66: /* paramAct: %empty  */
#line 435 "src/asin.y"
      { (yyval.parametros).ref = insTdD(-1, T_VACIO); (yyval.parametros).talla = 0; (yyval.parametros).error = FALSE; }
#line 1935 "asin.tab.c"
    break;

  case 67: /* paramAct: listParamAct  */
#line 436 "src/asin.y"
                            { (yyval.parametros) = (yyvsp[0].parametros); }
#line 1941 "asin.tab.c"
    break;

  case 68: /* listParamAct: expre  */
#line 440 "src/asin.y"
      {
          PARAMETROS vacio = { -1, 0, FALSE };
          (yyval.parametros) = argumento((yyvsp[0].cent), vacio, (yylsp[0]).first_line);
      }
#line 1950 "asin.tab.c"
    break;

  case 69: /* listParamAct: expre COMA_ listParamAct  */
#line 445 "src/asin.y"
      { (yyval.parametros) = argumento((yyvsp[-2].cent), (yyvsp[0].parametros), (yylsp[-2]).first_line); }
#line 1956 "asin.tab.c"
    break;

  case 82: /* opUna: MAS_  */
#line 453 "src/asin.y"
               { (yyval.cent) = T_ENTERO; }
#line 1962 "asin.tab.c"
    break;

  case 83: /* opUna: MENOS_  */
#line 454 "src/asin.y"
               { (yyval.cent) = T_ENTERO; }
#line 1968 "asin.tab.c"
    break;

  case 84: /* opUna: NOT_  */
#line 455 "src/asin.y"
               { (yyval.cent) = T_LOGICO; }
#line 1974 "asin.tab.c"
    break;


#line 1978 "asin.tab.c"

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
      yyerror (YY_("syntax error"));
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

  return yyresult;
}

#line 457 "src/asin.y"

