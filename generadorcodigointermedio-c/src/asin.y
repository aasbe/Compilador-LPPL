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
    if (insTdS(nombre, FUNCION, tipo, 0, si, ref))
        return TRUE;

    errorNombre(linea, "Identificador de funcion repetido", nombre);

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

static int declaraVariable(char *nombre, int tipo, int ref, int talla, int linea)
{
    if (!insTdS(nombre, VARIABLE, tipo, niv, dvar, ref)) {
        errorNombre(linea, "Identificador de variable repetido", nombre);
        free(nombre);
        return FALSE;
    } else if (talla > INT_MAX - dvar) {
        errorSemantico(linea, "Tamano del segmento de variables fuera de rango");
    } else {
        dvar += talla;
    }
    return TRUE;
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

static PARAMETROS argumento(int tipo, PARAMETROS resto, int linea)
{
    PARAMETROS resultado;
    resultado.talla = resto.talla + TALLA_TIPO_SIMPLE;
    resultado.error = resto.error || !esSimple(tipo);
    exigeSimple(tipo, linea, "El parametro actual debe ser de tipo simple");
    resultado.ref = resultado.error ? -1 : insTdD(resto.ref, tipo);
    return resultado;
}
static void emiteSimple(int op)
{
    emite(op, crArgNul(), crArgNul(), crArgNul());
}

static void emiteResultado(int op, TIPO_ARG arg)
{
    emite(op, crArgNul(), crArgNul(), arg);
}

static int salto(int op, TIPO_ARG a, TIPO_ARG b)
{
    int lista = creaLans(si);
    emite(op, a, b, crArgNul());
    return lista;
}

static void completaSalto(int lista)
{
    completaLans(lista, crArgEtq(si));
}

static EXPRESION temporal(int tipo)
{
    EXPRESION e = { tipo, creaVarTemp() };
    return e;
}

static TIPO_ARG posicion(EXPRESION e)
{
    return crArgPos(niv, e.d);
}

static EXPRESION valor(int tipo, int numero)
{
    EXPRESION e = temporal(tipo);
    emite(EASIG, crArgEnt(numero), crArgNul(), posicion(e));
    return e;
}

static EXPRESION operacion(EXPRESION a, int op, EXPRESION b,
                           int entrada, int salida, int linea, const char *mensaje)
{
    EXPRESION e = temporal(tipoOperacion(a.tipo, b.tipo, entrada, salida, linea, mensaje));
    emite(op, posicion(a), posicion(b), posicion(e));
    return e;
}

static EXPRESION comparacion(EXPRESION a, int op, EXPRESION b, int tipo)
{
    EXPRESION e = valor(tipo, 1);
    int lista = salto(op, posicion(a), posicion(b));
    emite(EASIG, crArgEnt(0), crArgNul(), posicion(e));
    completaSalto(lista);
    return e;
}

static DECLARACIONES declaraciones(void)
{
    DECLARACIONES d = { 0, NULL, NULL };
    return d;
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
    EXPRESION expre;
    RETORNO retorno;
    DECLARACIONES declaraciones;
    PROGRAMA programa;
    FUNCION_ATR funcion;
    BUCLE bucle;
    SELECCION seleccion;
    LOGICA logica;
}
%token <ident> ID_
%token <cent> CTE_
%token INT_ BOOL_ TRUE_ FALSE_ RETURN_ READ_ PRINT_ IF_ ELSE_ FOR_
%token SWITCH_ LESS_ EQUAL_ GREATER_
%token AND_ OR_ IGUAL_ DISTINTO_ MAYORIGUAL_ MENORIGUAL_ MAYOR_ MENOR_
%token ASIG_ MAS_ MENOS_ POR_ DIV_ NOT_
%token APAR_ CPAR_ ACORCH_ CCORCH_ ALLAVE_ CLLAVE_ PYC_ COMA_
%type <cent> declaFunc tipoSimp opUna opLogic opIgual opRel opAd opMul
%type <declaraciones> listDecla decla declaVar
%type <expre> expre expreLogic expreIgual expreRel expreAd expreMul expreUna expreSufi
%type <constante> constante
%type <parametros> paramForm listParamForm paramAct listParamAct restoParamAct
%type <retorno> bloque
%destructor { free($$); } <ident>

%%
programa
    : {
          niv = 0; dvar = 0; si = 0; cargaContexto(niv);
          $<programa>$.reserva = salto(INCTOP, crArgNul(), crArgNul());
          $<programa>$.salto = salto(GOTOS, crArgNul(), crArgNul());
      }
      listDecla
      {
          if ($2.principales == 0)
              errorSemantico(@2.last_line, "El programa no tiene funcion main");
          else if ($2.principales > 1)
              errorSemantico(@2.last_line, "El programa tiene mas de una funcion main");
          completaLans($<programa>1.reserva, crArgEnt(dvar));
          completaSalto($<programa>1.salto);
          INICIALIZACION *p = $2.primera;
          while (p != NULL) {
              emite(EASIG, crArgEnt(p->valor), crArgNul(), crArgPos(0, p->d));
              INICIALIZACION *siguiente = p->sig;
              free(p);
              p = siguiente;
          }
          SIMB principal = obtTdS("main");
          if (esFuncion(principal)) {
              INF info = obtTdD(principal.ref);
              emiteResultado(INCTOP, crArgEnt(info.tsp + TALLA_TIPO_SIMPLE + 1));
              emiteResultado(GOTOS, crArgEtq(principal.d));
          }
      }
    ;
listDecla
    : decla { $$ = $1; }
    | listDecla decla
      {
          $$ = $1;
          $$.principales += $2.principales;
          if ($2.primera != NULL) {
              if ($$.ultima != NULL) $$.ultima->sig = $2.primera;
              else $$.primera = $2.primera;
              $$.ultima = $2.ultima;
          }
      }
    ;
decla
    : declaVar { $$ = $1; }
    | declaFunc { $$ = declaraciones(); $$.principales = $1; }
    ;
declaVar
    : tipoSimp ID_ PYC_
      {
          $$ = declaraciones();
          declaraVariable($2, $1, -1, TALLA_TIPO_SIMPLE, @2.first_line);
      }
    | tipoSimp ID_ ASIG_ constante PYC_
      {
          $$ = declaraciones();
          if ($1 != $4.tipo)
              errorSemantico(@2.first_line, "Error de tipos en la inicializacion de la variable");
          int desplazamiento = dvar;
          if (declaraVariable($2, $1, -1, TALLA_TIPO_SIMPLE, @2.first_line)) {
              if (niv == 0) {
                  INICIALIZACION *p = malloc(sizeof *p);
                  if (p == NULL) { yyerror("Memoria insuficiente"); YYABORT; }
                  *p = (INICIALIZACION){ desplazamiento, $4.valor, NULL };
                  $$.primera = $$.ultima = p;
              } else {
                  emite(EASIG, crArgEnt($4.valor), crArgNul(), crArgPos(niv, desplazamiento));
              }
          }
      }
    | tipoSimp ID_ ACORCH_ CTE_ CCORCH_ PYC_
      {
          $$ = declaraciones();
          int elementos = $4;
          if (elementos <= 0) {
              errorSemantico(@4.first_line, "Talla inapropiada del array: debe ser positiva");
              elementos = 0;
          }
          int ref = insTdA($1, elementos);
          declaraVariable($2, T_ARRAY, ref, elementos * TALLA_TIPO_SIMPLE, @2.first_line);
      }
    ;
constante
    : CTE_  { $$.tipo = T_ENTERO; $$.valor = $1; }
    | TRUE_ { $$.tipo = T_LOGICO; $$.valor = 1; }
    | FALSE_ { $$.tipo = T_LOGICO; $$.valor = 0; }
    ;
tipoSimp
    : INT_ { $$ = T_ENTERO; }
    | BOOL_ { $$ = T_LOGICO; }
    ;
declaFunc
    : tipoSimp ID_
      {
          $<cent>$ = dvar;
          niv = 1; cargaContexto(niv); dvar = 0;
      }
      APAR_ paramForm CPAR_
      {
          $<funcion>$.correcta = registraFuncion($2, $1, $5.ref, @2.first_line);
          emiteSimple(PUSHFP);
          emiteSimple(FPTOP);
          $<funcion>$.reserva = salto(INCTOP, crArgNul(), crArgNul());
      }
      bloque
      {
          if (!$<funcion>7.correcta)
              errorSemantico($8.linea, "Declaracion de funcion incorrecta al comprobar el return");
          else if ($8.expre.tipo != T_ERROR && $8.expre.tipo != $1)
              errorSemantico($8.linea, "Error de tipos en el return de la funcion");
          INF info = obtTdD($5.ref);
          completaLans($<funcion>7.reserva, crArgEnt(dvar));
          emite(EASIG, posicion($8.expre), crArgNul(),
                crArgPos(niv, -(TALLA_SEGENLACES + info.tsp + TALLA_TIPO_SIMPLE)));
          emiteSimple(TOPFP);
          emiteSimple(FPPOP);
          $$ = strcmp($2, "main") == 0;
          emiteSimple($$ ? FIN : RET);
          if (verTdS) mostrarTdS();
          descargaContexto(niv);
          niv = 0; dvar = $<cent>3;
          if (!$<funcion>7.correcta) free($2);
      }
    ;
paramForm
    : %empty { $$.ref = insTdD(-1, T_VACIO); $$.talla = 0; $$.error = FALSE; }
    | listParamForm { $$ = $1; }
    ;
listParamForm
    : tipoSimp ID_
      {
          $$.ref = insTdD(-1, $1); $$.talla = TALLA_TIPO_SIMPLE; $$.error = FALSE;
          if (!insTdS($2, PARAMETRO, $1, niv, -(TALLA_SEGENLACES + $$.talla), -1)) {
              errorNombre(@2.first_line, "Identificador de parametro repetido", $2);
              free($2);
          }
      }
    | tipoSimp ID_ COMA_ listParamForm
      {
          $$.ref = insTdD($4.ref, $1); $$.talla = $4.talla + TALLA_TIPO_SIMPLE; $$.error = FALSE;
          if (!insTdS($2, PARAMETRO, $1, niv, -(TALLA_SEGENLACES + $$.talla), -1)) {
              errorNombre(@2.first_line, "Identificador de parametro repetido", $2);
              free($2);
          }
      }
    ;
bloque
    : ALLAVE_ declaVarLocal listInst RETURN_ expre PYC_ CLLAVE_
      { $$.expre = $5; $$.linea = @4.first_line; }
    ;
declaVarLocal : %empty | declaVarLocal declaVar ;
listInst : %empty | listInst inst ;
inst
    : ALLAVE_ listInst CLLAVE_
    | instExpre | instEntSal | instSelec | instIter | instSwitch
    ;
instSwitch
    : SWITCH_ ID_ ALLAVE_
      {
          SIMB simbolo = consulta($2, @2.first_line);
          if (simbolo.t != T_ERROR && (simbolo.t != T_ENTERO || esFuncion(simbolo)))
              errorSemantico(@2.first_line, "El identificador del SWITCH debe ser una variable entera");
          EXPRESION e = valor(T_ENTERO, 0);
          if (simbolo.t == T_ENTERO && !esFuncion(simbolo))
              emite(EASIG, crArgPos(simbolo.n, simbolo.d), crArgNul(), posicion(e));
          $<seleccion>$.igual = salto(EIGUAL, posicion(e), crArgEnt(0));
          $<seleccion>$.mayor = salto(EMAY, posicion(e), crArgEnt(0));
          free($2);
      }
      LESS_ inst
      {
          $<cent>$ = salto(GOTOS, crArgNul(), crArgNul());
          completaSalto($<seleccion>4.igual);
      }
      EQUAL_ inst
      {
          $<cent>$ = fusionaLans($<cent>7, salto(GOTOS, crArgNul(), crArgNul()));
          completaSalto($<seleccion>4.mayor);
      }
      GREATER_ inst CLLAVE_
      { completaSalto($<cent>10); }
    ;
instExpre
    : expre PYC_ { exigeSimple($1.tipo, @1.first_line, "La expresion debe ser de tipo simple"); }
    | PYC_
    ;
instEntSal
    : READ_ APAR_ ID_ CPAR_ PYC_
      {
          SIMB simbolo = consulta($3, @3.first_line);
          if (simbolo.t != T_ERROR && (simbolo.t != T_ENTERO || esFuncion(simbolo)))
              errorSemantico(@3.first_line, "El argumento del read debe ser una variable entera");
          else if (simbolo.t == T_ENTERO)
              emiteResultado(EREAD, crArgPos(simbolo.n, simbolo.d));
          free($3);
      }
    | PRINT_ APAR_ expre CPAR_ PYC_
      {
          exigeTipo($3.tipo, T_ENTERO, @3.first_line, "La expresion del print debe ser entera");
          emiteResultado(EWRITE, posicion($3));
      }
    ;
instSelec
    : IF_ APAR_ expre CPAR_
      {
          exigeTipo($3.tipo, T_LOGICO, @3.first_line, "La expresion del if debe ser logica");
          $<cent>$ = salto(EIGUAL, posicion($3), crArgEnt(0));
      }
      inst ELSE_
      {
          $<cent>$ = salto(GOTOS, crArgNul(), crArgNul());
          completaSalto($<cent>5);
      }
      inst
      { completaSalto($<cent>8); }
    ;
instIter
    : FOR_ APAR_ expreOP PYC_
      { $<cent>$ = si; }
      expre PYC_
      {
          exigeTipo($6.tipo, T_LOGICO, @6.first_line, "La expresion del for debe ser logica");
          $<bucle>$.prueba = $<cent>5;
          $<bucle>$.salida = salto(EIGUAL, posicion($6), crArgEnt(0));
          $<bucle>$.cuerpo = salto(GOTOS, crArgNul(), crArgNul());
          $<bucle>$.incremento = si;
      }
      expreOP CPAR_
      {
          emiteResultado(GOTOS, crArgEtq($<bucle>8.prueba));
          completaSalto($<bucle>8.cuerpo);
      }
      inst
      {
          emiteResultado(GOTOS, crArgEtq($<bucle>8.incremento));
          completaSalto($<bucle>8.salida);
      }
    ;
expreOP
    : %empty
    | expre { exigeSimple($1.tipo, @1.first_line, "La expresion opcional del for debe ser de tipo simple"); }
    ;
expre
    : expreLogic { $$ = $1; }
    | ID_ ASIG_ expre
      {
          SIMB simbolo = consulta($1, @1.first_line);
          $$ = $3; $$.tipo = T_ERROR;
          if (simbolo.t != T_ERROR) {
              if (!esSimple(simbolo.t) || esFuncion(simbolo))
                  errorSemantico(@1.first_line, "El destino de la asignacion debe ser una variable simple");
              else if ($3.tipo != T_ERROR) {
                  if (simbolo.t != $3.tipo)
                      errorSemantico(@1.first_line, "Error de tipos en la asignacion");
                  else {
                      $$.tipo = simbolo.t;
                      emite(EASIG, posicion($3), crArgNul(), crArgPos(simbolo.n, simbolo.d));
                  }
              }
          }
          free($1);
      }
    | ID_ ACORCH_ expre CCORCH_ ASIG_ expre
      {
          int tipo = tipoElemento($1, $3.tipo, @1.first_line, @3.first_line);
          $$ = $6; $$.tipo = T_ERROR;
          if (tipo != T_ERROR && $6.tipo != T_ERROR) {
              if (tipo != $6.tipo)
                  errorSemantico(@1.first_line, "Error de tipos en la asignacion a un array");
              else {
                  $$.tipo = tipo;
                  SIMB s = obtTdS($1);
                  emite(EVA, crArgPos(s.n, s.d), posicion($3), posicion($6));
              }
          }
          free($1);
      }
    ;
expreLogic
    : expreIgual { $$ = $1; }
    | expreLogic opLogic
      {
          $<logica>$.expre = temporal(T_LOGICO);
          emite(EASIG, posicion($1), crArgNul(), posicion($<logica>$.expre));
          $<logica>$.salto = salto($2, posicion($1), crArgEnt(0));
      }
      expreIgual
      {
          $$ = $<logica>3.expre;
          $$.tipo = tipoOperacion($1.tipo, $4.tipo, T_LOGICO, T_LOGICO,
                                 @2.first_line, "Error de tipos en la expresion logica");
          emite(EASIG, posicion($4), crArgNul(), posicion($$));
          completaSalto($<logica>3.salto);
      }
    ;
expreIgual
    : expreRel { $$ = $1; }
    | expreIgual opIgual expreRel
      {
          int tipo = T_ERROR;
          if ($1.tipo != T_ERROR && $3.tipo != T_ERROR) {
              if (esSimple($1.tipo) && $1.tipo == $3.tipo) tipo = T_LOGICO;
              else errorSemantico(@2.first_line, "Error de tipos en la expresion de igualdad");
          }
          $$ = comparacion($1, $2, $3, tipo);
      }
    ;
expreRel
    : expreAd { $$ = $1; }
    | expreRel opRel expreAd
      {
          int tipo = tipoOperacion($1.tipo, $3.tipo, T_ENTERO, T_LOGICO,
                                   @2.first_line, "Error de tipos en la expresion relacional");
          $$ = comparacion($1, $2, $3, tipo);
      }
    ;
expreAd
    : expreMul { $$ = $1; }
    | expreAd opAd expreMul
      { $$ = operacion($1, $2, $3, T_ENTERO, T_ENTERO, @2.first_line, "Error de tipos en la expresion aditiva"); }
    ;
expreMul
    : expreUna { $$ = $1; }
    | expreMul opMul expreUna
      { $$ = operacion($1, $2, $3, T_ENTERO, T_ENTERO, @2.first_line, "Error de tipos en la expresion multiplicativa"); }
    ;
expreUna
    : expreSufi { $$ = $1; }
    | opUna expreUna
      {
          int tipo = $1 == NOT_ ? T_LOGICO : T_ENTERO;
          if ($2.tipo != T_ERROR && $2.tipo != tipo)
              errorSemantico(@1.first_line, "Error de tipos en la expresion unaria");
          if ($2.tipo != tipo) tipo = T_ERROR;
          $$ = temporal(tipo);
          if ($1 == NOT_)
              emite(EDIF, crArgEnt(1), posicion($2), posicion($$));
          else
              emite($1 == MENOS_ ? ESIG : EASIG, posicion($2), crArgNul(), posicion($$));
      }
    ;
expreSufi
    : constante { $$ = valor($1.tipo, $1.valor); }
    | APAR_ expre CPAR_ { $$ = $2; }
    | ID_
      {
          SIMB simbolo = consulta($1, @1.first_line);
          $$ = valor(simbolo.t, 0);
          if (esFuncion(simbolo)) {
              errorNombre(@1.first_line, "La funcion debe utilizarse mediante una llamada", $1);
              $$.tipo = T_ERROR;
          } else if (esSimple(simbolo.t)) {
              emite(EASIG, crArgPos(simbolo.n, simbolo.d), crArgNul(), posicion($$));
          }
          free($1);
      }
    | ID_ ACORCH_ expre CCORCH_
      {
          int tipo = tipoElemento($1, $3.tipo, @1.first_line, @3.first_line);
          $$ = valor(tipo, 0);
          if (tipo != T_ERROR) {
              SIMB simbolo = obtTdS($1);
              emite(EAV, crArgPos(simbolo.n, simbolo.d), posicion($3), posicion($$));
          }
          free($1);
      }
    | ID_ APAR_
      { emiteResultado(EPUSH, crArgEnt(0)); }
      paramAct CPAR_
      {
          SIMB simbolo = consulta($1, @1.first_line);
          $$ = temporal(T_ERROR);
          if (simbolo.t != T_ERROR) {
              if (!esFuncion(simbolo))
                  errorNombre(@1.first_line, "El objeto llamado no es una funcion", $1);
              else if (!$4.error) {
                  if (!cmpDom(simbolo.ref, $4.ref))
                      errorSemantico(@1.first_line, "El dominio de los parametros actuales no coincide con el de la funcion");
                  else {
                      $$.tipo = simbolo.t;
                      emiteResultado(CALL, crArgEtq(simbolo.d));
                  }
              }
          }
          emiteResultado(DECTOP, crArgEnt($4.talla));
          emiteResultado(EPOP, posicion($$));
          free($1);
      }
    ;
paramAct
    : %empty { $$.ref = insTdD(-1, T_VACIO); $$.talla = 0; $$.error = FALSE; }
    | listParamAct { $$ = $1; }
    ;
listParamAct
    : expre
      { emiteResultado(EPUSH, posicion($1)); }
      restoParamAct
      { $$ = argumento($1.tipo, $3, @1.first_line); }
    ;
restoParamAct
    : %empty { $$.ref = -1; $$.talla = 0; $$.error = FALSE; }
    | COMA_ listParamAct { $$ = $2; }
    ;
opLogic : AND_ { $$ = EIGUAL; } | OR_ { $$ = EDIST; } ;
opIgual : IGUAL_ { $$ = EIGUAL; } | DISTINTO_ { $$ = EDIST; } ;
opRel
    : MAYOR_ { $$ = EMAY; } | MENOR_ { $$ = EMEN; }
    | MAYORIGUAL_ { $$ = EMAYEQ; } | MENORIGUAL_ { $$ = EMENEQ; }
    ;
opAd : MAS_ { $$ = ESUM; } | MENOS_ { $$ = EDIF; } ;
opMul : POR_ { $$ = EMULT; } | DIV_ { $$ = EDIVI; } ;
opUna : MAS_ { $$ = MAS_; } | MENOS_ { $$ = MENOS_; } | NOT_ { $$ = NOT_; } ;
%%
