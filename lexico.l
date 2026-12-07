%{
/*
 * lexico.l - Analisador léxico (Flex)
 *
 * Reconhece os tokens da linguagem. Cada comando termina no fim da linha.
 */
#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "sintatico.tab.h"
%}

%option noyywrap
%option nounput
%option noinput

DIGITO   [0-9]

%%

[ \t\r]+                    { /* espaços, tabs e \r (arquivos do Windows) */ }

\n                          { return FIM_LINHA; }

"print"                     { return PRINT; }

{DIGITO}+("."{DIGITO}+)?([eE][+-]?{DIGITO}+)? |
"."{DIGITO}+                {
                              yylval.num = atof(yytext);
                              return NUM;
                            }

"+"|"-"|"*"|"/"|"%"|"^"|"("|")" {
                              return yytext[0];
                            }

.                           {
                              fprintf(stderr, "Erro léxico: caractere inválido '%s'\n", yytext);
                            }

<<EOF>>                     {
                              /* Envia um fim de linha extra no fim do arquivo,
                                 para aceitar arquivos sem a última quebra de linha */
                              static int fim_enviado = 0;
                              if (!fim_enviado) {
                                  fim_enviado = 1;
                                  return FIM_LINHA;
                              }
                              return 0;
                            }

%%