#ifndef _HEADER_H
#define _HEADER_H

#include <stdio.h>
#include "libtds.h"

#define TRUE 1
#define FALSE 0

#define TALLA_TIPO_SIMPLE 1
#define TALLA_SEGENLACES 2

/* Atributos empleados por las acciones semanticas de Bison. */
typedef struct { int tipo; int valor; } CONSTANTE;
typedef struct { int ref; int talla; int error; } PARAMETROS;
typedef struct { int tipo; int linea; } RETORNO;

extern int yylex(void);
extern int yyparse(void);
extern FILE *yyin;
extern int yylineno;
extern char *yytext;

extern void yyerror(const char *msg);
extern void errorSemantico(int linea, const char *msg);
extern int verbosidad;
extern int verTdS;
extern int numErrores;

#endif
