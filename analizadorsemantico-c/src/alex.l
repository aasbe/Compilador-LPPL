/*****************************************************************************/
/* Analizador lexico de MenosC                                               */
/*****************************************************************************/
%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include "header.h"
#include "asin.tab.h"
#define retornar(token) return (token)

/* Bison conserva la linea de cada simbolo para los errores semanticos. */
#define YY_USER_ACTION \
    yylloc.first_line = yylloc.last_line = yylineno;

/* Las constantes no llevan signo. strtol toma su parte entera, tanto con
   punto como con coma decimal, y devuelve cero si empieza por el separador. */
static int valorConstante(const char *lexema)
{
    long valor;
    errno = 0;
    valor = strtol(lexema, NULL, 10);
    if (errno == ERANGE || valor > INT_MAX) {
        yyerror("Constante numerica fuera del rango entero");
        return 0;
    }
    return (int)valor;
}
%}

%option noinput nounput yylineno noyywrap

delimitador    [ \t\r\n]+
letra          [a-zA-Z]
digito         [0-9]
entero         {digito}+
real           ({digito}+\.{digito}*|\.{digito}+|{digito}*,{digito}+)
identificador  {letra}({letra}|{digito}|_)*

%%
{delimitador}   { /* Ignorar separadores */ }
"//"[^\n]*      { /* Ignorar comentarios hasta fin de linea */ }

"true"          { retornar(TRUE_); }
"false"         { retornar(FALSE_); }
"int"           { retornar(INT_); }
"bool"          { retornar(BOOL_); }
"return"        { retornar(RETURN_); }
"read"          { retornar(READ_); }
"print"         { retornar(PRINT_); }
"if"            { retornar(IF_); }
"else"          { retornar(ELSE_); }
"for"           { retornar(FOR_); }
"SWITCH"        { retornar(SWITCH_); }
"LESS"          { retornar(LESS_); }
"EQUAL"         { retornar(EQUAL_); }
"GREATER"       { retornar(GREATER_); }

"&&"            { retornar(AND_); }
"||"            { retornar(OR_); }
"=="            { retornar(IGUAL_); }
"!="            { retornar(DISTINTO_); }
">="            { retornar(MAYORIGUAL_); }
"<="            { retornar(MENORIGUAL_); }
">"             { retornar(MAYOR_); }
"<"             { retornar(MENOR_); }
"="             { retornar(ASIG_); }
"+"             { retornar(MAS_); }
"-"             { retornar(MENOS_); }
"*"             { retornar(POR_); }
"/"             { retornar(DIV_); }
"!"             { retornar(NOT_); }
"("             { retornar(APAR_); }
")"             { retornar(CPAR_); }
"["             { retornar(ACORCH_); }
"]"             { retornar(CCORCH_); }
"{"             { retornar(ALLAVE_); }
"}"             { retornar(CLLAVE_); }
";"             { retornar(PYC_); }
","             { retornar(COMA_); }

{real}          { yylval.cent = valorConstante(yytext); retornar(CTE_); }
{entero}        { yylval.cent = valorConstante(yytext); retornar(CTE_); }
{identificador} {
    /* La TdS conserva el puntero: el nombre debe sobrevivir a yytext. */
    yylval.ident = strdup(yytext);
    if (yylval.ident == NULL) {
        fprintf(stderr, "Memoria insuficiente para un identificador\n");
        exit(EXIT_FAILURE);
    }
    retornar(ID_);
}
.               { yyerror("Caracter desconocido"); }
%%
