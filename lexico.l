%{
/*
 * lexico.l - Analisador léxico (Flex)
 *
 * Reconhece números, identificadores, strings, operadores,
 * palavras reservadas (if, print, sqrt, pow) e quebras de linha.
 * Cada comando da linguagem termina no fim da linha.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "sintatico.tab.h"

int linha_token = 1;    /* linha do último token devolvido ao parser */
int erro_lexico = 0;    /* evita mensagem duplicada (léxica + sintática) */

/* Antes de cada token, guarda a linha em que ele está */
#define YY_USER_ACTION linha_token = yylineno;

/* Copia o conteúdo de uma string sem as aspas, tratando \n \t \" \\ */
static char *copiar_string(const char *texto, int tam)
{
    char *s = malloc(tam + 1);
    int j = 0;
    for (int i = 1; i < tam - 1; i++) {          /* ignora as aspas */
        if (texto[i] == '\\' && i + 1 < tam - 1) {
            i++;
            switch (texto[i]) {
            case 'n':  s[j++] = '\n'; break;
            case 't':  s[j++] = '\t'; break;
            default:   s[j++] = texto[i]; break; /* \" e \\ */
            }
        } else {
            s[j++] = texto[i];
        }
    }
    s[j] = '\0';
    return s;
}
%}

%option noyywrap
%option yylineno
%option nounput
%option noinput

DIGITO   [0-9]
LETRA    [A-Za-z_]

%%

[ \t\r]+                    { /* espaços, tabs e \r (arquivos do Windows) */ }
"#".*                       { /* comentário até o fim da linha */ }

\n                          { linha_token = yylineno - 1; return FIM_LINHA; }

"if"                        { return IF; }
"print"                     { return PRINT; }
"sqrt"                      { return SQRT; }
"pow"                       { return POW; }

{DIGITO}+("."{DIGITO}+)?([eE][+-]?{DIGITO}+)? |
"."{DIGITO}+                {
                              yylval.num = atof(yytext);
                              return NUM;
                            }

{LETRA}({LETRA}|{DIGITO})*  {
                              yylval.texto = strdup(yytext);
                              return ID;
                            }

\"(\\.|[^\\"\n])*\"         {
                              yylval.texto = copiar_string(yytext, yyleng);
                              return STRING;
                            }

\"(\\.|[^\\"\n])*           {
                              fprintf(stderr, "Erro léxico (linha %d): string não fechada\n", linha_token);
                              erro_lexico = 1;
                              return INVALIDO;
                            }

">="                        { yylval.op = CMP_MAIOR_IG; return CMP; }
"<="                        { yylval.op = CMP_MENOR_IG; return CMP; }
"=="                        { yylval.op = CMP_IGUAL;    return CMP; }
"!="                        { yylval.op = CMP_DIF;      return CMP; }
">"                         { yylval.op = CMP_MAIOR;    return CMP; }
"<"                         { yylval.op = CMP_MENOR;    return CMP; }

"+"|"-"|"*"|"/"|"%"|"^"|"="|"("|")"|","|":" {
                              return yytext[0];
                            }

.                           {
                              fprintf(stderr, "Erro léxico (linha %d): caractere inválido '%s'\n",
                                      linha_token, yytext);
                              erro_lexico = 1;
                              return INVALIDO;
                            }

<<EOF>>                     {
                              /* Envia um fim de linha extra no fim do arquivo,
                                 para aceitar arquivos sem a última quebra de linha */
                              static int fim_enviado = 0;
                              if (!fim_enviado) {
                                  fim_enviado = 1;
                                  linha_token = yylineno;
                                  return FIM_LINHA;
                              }
                              return 0;
                            }

%%
