#ifndef _HEADER_H
#define _HEADER_H

#include <stdio.h>
#include "libtds.h"
#include "libgci.h"

#define TRUE 1
#define FALSE 0

#define TALLA_TIPO_SIMPLE 1
#define TALLA_SEGENLACES 2

typedef struct { int tipo; int valor; } CONSTANTE;
typedef struct { int ref; int talla; int error; } PARAMETROS;
typedef struct { int tipo; int d; } EXPRESION;
typedef struct { EXPRESION expre; int linea; } RETORNO;
typedef struct inicializacion {
    int d;
    int valor;
    struct inicializacion *sig;
} INICIALIZACION;
typedef struct {
    int principales;
    INICIALIZACION *primera;
    INICIALIZACION *ultima;
} DECLARACIONES;
typedef struct { int reserva; int salto; } PROGRAMA;
typedef struct { int correcta; int reserva; } FUNCION_ATR;
typedef struct { int prueba; int salida; int cuerpo; int incremento; } BUCLE;
typedef struct { int igual; int mayor; } SELECCION;
typedef struct { EXPRESION expre; int salto; } LOGICA;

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
