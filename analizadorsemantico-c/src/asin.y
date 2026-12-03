/* MenosC: gramatica de la Figura 1 y acciones semanticas de la Parte II. */
%code requires {
#include "header.h"
}
%{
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
%}

%defines
%locations
%start programa
%union {
    char *ident;
    int cent;
    CONSTANTE constante;
    PARAMETROS parametros;
    RETORNO retorno;
}
%token <ident> ID_
%token <cent> CTE_
%token INT_ BOOL_ TRUE_ FALSE_ RETURN_ READ_ PRINT_ IF_ ELSE_ FOR_
%token SWITCH_ LESS_ EQUAL_ GREATER_
%token AND_ OR_ IGUAL_ DISTINTO_ MAYORIGUAL_ MENORIGUAL_ MAYOR_ MENOR_
%token ASIG_ MAS_ MENOS_ POR_ DIV_ NOT_
%token APAR_ CPAR_ ACORCH_ CCORCH_ ALLAVE_ CLLAVE_ PYC_ COMA_
%type <cent> listDecla decla declaFunc tipoSimp
%type <cent> expre expreLogic expreIgual expreRel expreAd expreMul
%type <cent> expreUna expreSufi opUna
%type <constante> constante
%type <parametros> paramForm listParamForm paramAct listParamAct
%type <retorno> bloque
%destructor { free($$); } <ident>

%%
programa
    : { niv = 0; dvar = 0; cargaContexto(niv); }
      listDecla
      {
          if ($2 == 0)
              errorSemantico(@2.last_line, "El programa no tiene funcion main");
          else if ($2 > 1)
              errorSemantico(@2.last_line, "El programa tiene mas de una funcion main");
      }
    ;
listDecla
    : decla                 { $$ = $1; }
    | listDecla decla       { $$ = $1 + $2; }
    ;
decla
    : declaVar              { $$ = 0; }
    | declaFunc             { $$ = $1; }
    ;
declaVar
    : tipoSimp ID_ PYC_
      { declaraVariable($2, $1, -1, TALLA_TIPO_SIMPLE, @2.first_line); }
    | tipoSimp ID_ ASIG_ constante PYC_
      {
          if ($1 != $4.tipo)
              errorSemantico(@2.first_line, "Error de tipos en la inicializacion de la variable");
          declaraVariable($2, $1, -1, TALLA_TIPO_SIMPLE, @2.first_line);
      }
    | tipoSimp ID_ ACORCH_ CTE_ CCORCH_ PYC_
      {
          int elementos = $4;
          if (elementos <= 0) {
              errorSemantico(@4.first_line, "Talla inapropiada del array: debe ser positiva");
              elementos = 0;
          }
          int ref = insTdA($1, elementos);
          declaraVariable($2, T_ARRAY, ref, elementos * TALLA_TIPO_SIMPLE,
                          @2.first_line);
      }
    ;
constante
    : CTE_     { $$.tipo = T_ENTERO; $$.valor = $1; }
    | TRUE_    { $$.tipo = T_LOGICO; $$.valor = 1; }
    | FALSE_   { $$.tipo = T_LOGICO; $$.valor = 0; }
    ;
tipoSimp
    : INT_     { $$ = T_ENTERO; }
    | BOOL_    { $$ = T_LOGICO; }
    ;
declaFunc
    : tipoSimp ID_
      {
          $<cent>$ = dvar;
          niv = 1;
          cargaContexto(niv);
          dvar = 0;
      }
      APAR_ paramForm CPAR_
      {
          /* La cabecera debe ser visible durante el cuerpo: recursividad. */
          $<cent>$ = registraFuncion($2, $1, $5.ref, @2.first_line);
      }
      bloque
      {
          if (!$<cent>7)
              errorSemantico($8.linea, "Declaracion de funcion incorrecta al comprobar el return");
          else if ($8.tipo != T_ERROR && $8.tipo != $1)
              errorSemantico($8.linea, "Error de tipos en el return de la funcion");
          if (verTdS)
              mostrarTdS();
          descargaContexto(niv);
          niv = 0;
          dvar = $<cent>3;
          $$ = strcmp($2, "main") == 0;
          if (!$<cent>7)
              free($2);
      }
    ;
paramForm
    : %empty
      { $$.ref = insTdD(-1, T_VACIO); $$.talla = 0; $$.error = FALSE; }
    | listParamForm         { $$ = $1; }
    ;
listParamForm
    : tipoSimp ID_
      {
          $$.ref = insTdD(-1, $1);
          $$.talla = TALLA_TIPO_SIMPLE;
          $$.error = FALSE;
          if (!insTdS($2, PARAMETRO, $1, niv,
                      -(TALLA_SEGENLACES + $$.talla), -1)) {
              errorNombre(@2.first_line, "Identificador de parametro repetido", $2);
              free($2);
          }
      }
    | tipoSimp ID_ COMA_ listParamForm
      {
          $$.ref = insTdD($4.ref, $1);
          $$.talla = $4.talla + TALLA_TIPO_SIMPLE;
          $$.error = FALSE;
          if (!insTdS($2, PARAMETRO, $1, niv,
                      -(TALLA_SEGENLACES + $$.talla), -1)) {
              errorNombre(@2.first_line, "Identificador de parametro repetido", $2);
              free($2);
          }
      }
    ;
bloque
    : ALLAVE_ declaVarLocal listInst RETURN_ expre PYC_ CLLAVE_
      { $$.tipo = $5; $$.linea = @4.first_line; }
    ;
declaVarLocal : %empty | declaVarLocal declaVar ;
listInst      : %empty | listInst inst ;
inst
    : ALLAVE_ listInst CLLAVE_
    | instExpre | instEntSal | instSelec | instIter | instSwitch
    ;
instSwitch
    : SWITCH_ ID_ ALLAVE_ Less Equal Greater CLLAVE_
      {
          SIMB simbolo = consulta($2, @2.first_line);
          if (simbolo.t != T_ERROR &&
              (simbolo.t != T_ENTERO || esFuncion(simbolo)))
              errorSemantico(@2.first_line, "El identificador del SWITCH debe ser una variable entera");
          free($2);
      }
    ;
Less       : LESS_ inst ;
Equal      : EQUAL_ inst ;
Greater    : GREATER_ inst ;
instExpre
    : expre PYC_
      { exigeSimple($1, @1.first_line, "La expresion debe ser de tipo simple"); }
    | PYC_
    ;
instEntSal
    : READ_ APAR_ ID_ CPAR_ PYC_
      {
          SIMB simbolo = consulta($3, @3.first_line);
          if (simbolo.t != T_ERROR &&
              (simbolo.t != T_ENTERO || esFuncion(simbolo)))
              errorSemantico(@3.first_line, "El argumento del read debe ser una variable entera");
          free($3);
      }
    | PRINT_ APAR_ expre CPAR_ PYC_
      { exigeTipo($3, T_ENTERO, @3.first_line, "La expresion del print debe ser entera"); }
    ;
instSelec
    : IF_ APAR_ expre CPAR_ inst ELSE_ inst
      { exigeTipo($3, T_LOGICO, @3.first_line, "La expresion del if debe ser logica"); }
    ;
instIter
    : FOR_ APAR_ expreOP PYC_ expre PYC_ expreOP CPAR_ inst
      { exigeTipo($5, T_LOGICO, @5.first_line, "La expresion del for debe ser logica"); }
    ;
expreOP
    : %empty
    | expre
      { exigeSimple($1, @1.first_line, "La expresion opcional del for debe ser de tipo simple"); }
    ;
expre
    : expreLogic            { $$ = $1; }
    | ID_ ASIG_ expre
      {
          SIMB simbolo = consulta($1, @1.first_line);
          $$ = T_ERROR;
          if (simbolo.t != T_ERROR) {
              if (!esSimple(simbolo.t) || esFuncion(simbolo))
                  errorSemantico(@1.first_line, "El destino de la asignacion debe ser una variable simple");
              else if ($3 != T_ERROR) {
                  if (simbolo.t != $3)
                      errorSemantico(@1.first_line, "Error de tipos en la asignacion");
                  else
                      $$ = simbolo.t;
              }
          }
          free($1);
      }
    | ID_ ACORCH_ expre CCORCH_ ASIG_ expre
      {
          int tipo = tipoElemento($1, $3, @1.first_line, @3.first_line);
          $$ = T_ERROR;
          if (tipo != T_ERROR && $6 != T_ERROR) {
              if (tipo != $6)
                  errorSemantico(@1.first_line, "Error de tipos en la asignacion a un array");
              else
                  $$ = tipo;
          }
          free($1);
      }
    ;
expreLogic
    : expreIgual            { $$ = $1; }
    | expreLogic opLogic expreIgual
      { $$ = tipoOperacion($1, $3, T_LOGICO, T_LOGICO, @2.first_line,
                           "Error de tipos en la expresion logica"); }
    ;
expreIgual
    : expreRel              { $$ = $1; }
    | expreIgual opIgual expreRel
      {
          $$ = T_ERROR;
          if ($1 != T_ERROR && $3 != T_ERROR) {
              if (esSimple($1) && $1 == $3)
                  $$ = T_LOGICO;
              else
                  errorSemantico(@2.first_line, "Error de tipos en la expresion de igualdad");
          }
      }
    ;
expreRel
    : expreAd               { $$ = $1; }
    | expreRel opRel expreAd
      { $$ = tipoOperacion($1, $3, T_ENTERO, T_LOGICO, @2.first_line,
                           "Error de tipos en la expresion relacional"); }
    ;
expreAd
    : expreMul              { $$ = $1; }
    | expreAd opAd expreMul
      { $$ = tipoOperacion($1, $3, T_ENTERO, T_ENTERO, @2.first_line,
                           "Error de tipos en la expresion aditiva"); }
    ;
expreMul
    : expreUna              { $$ = $1; }
    | expreMul opMul expreUna
      { $$ = tipoOperacion($1, $3, T_ENTERO, T_ENTERO, @2.first_line,
                           "Error de tipos en la expresion multiplicativa"); }
    ;
expreUna
    : expreSufi             { $$ = $1; }
    | opUna expreUna
      {
          $$ = T_ERROR;
          if ($2 != T_ERROR) {
              if ($1 == $2)
                  $$ = $2;
              else
                  errorSemantico(@1.first_line, "Error de tipos en la expresion unaria");
          }
      }
    ;
expreSufi
    : constante             { $$ = $1.tipo; }
    | APAR_ expre CPAR_      { $$ = $2; }
    | ID_
      {
          SIMB simbolo = consulta($1, @1.first_line);
          $$ = simbolo.t;
          if (esFuncion(simbolo)) {
              errorNombre(@1.first_line, "La funcion debe utilizarse mediante una llamada", $1);
              $$ = T_ERROR;
          }
          free($1);
      }
    | ID_ ACORCH_ expre CCORCH_
      {
          $$ = tipoElemento($1, $3, @1.first_line, @3.first_line);
          free($1);
      }
    | ID_ APAR_ paramAct CPAR_
      {
          SIMB simbolo = consulta($1, @1.first_line);
          $$ = T_ERROR;
          if (simbolo.t != T_ERROR) {
              if (!esFuncion(simbolo))
                  errorNombre(@1.first_line, "El objeto llamado no es una funcion", $1);
              else if (!$3.error) {
                  if (!cmpDom(simbolo.ref, $3.ref))
                      errorSemantico(@1.first_line, "El dominio de los parametros actuales no coincide con el de la funcion");
                  else
                      $$ = simbolo.t;
              }
          }
          free($1);
      }
    ;
paramAct
    : %empty
      { $$.ref = insTdD(-1, T_VACIO); $$.talla = 0; $$.error = FALSE; }
    | listParamAct          { $$ = $1; }
    ;
listParamAct
    : expre
      {
          PARAMETROS vacio = { -1, 0, FALSE };
          $$ = argumento($1, vacio, @1.first_line);
      }
    | expre COMA_ listParamAct
      { $$ = argumento($1, $3, @1.first_line); }
    ;
opLogic    : AND_ | OR_ ;
opIgual    : IGUAL_ | DISTINTO_ ;
opRel      : MAYOR_ | MENOR_ | MAYORIGUAL_ | MENORIGUAL_ ;
opAd       : MAS_ | MENOS_ ;
opMul      : POR_ | DIV_ ;
opUna
    : MAS_     { $$ = T_ENTERO; }
    | MENOS_   { $$ = T_ENTERO; }
    | NOT_     { $$ = T_LOGICO; }
    ;
%%
