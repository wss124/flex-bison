%{
/*
 * sintatico.y - Analisador sintático (Bison) e programa principal
 *
 * Gramática da linguagem. Cada linha é um comando:
 *   - atribuição:  x = expressão
 *   - impressão:   print arg1, arg2, ...   (textos, variáveis, expressões)
 *   - condicional: if condição  comando   (o comando pode vir na linha de baixo)
 *
 * Ao reconhecer um comando completo, o parser monta a árvore dele,
 * executa e libera a memória (interpretação linha a linha).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

extern FILE *yyin;
extern char *yytext;
extern int erro_lexico;

static int total_erros = 0;
%}

%union {
    double num;     /* valor de NUM                     */
    char  *texto;   /* nome de ID ou conteúdo de STRING */
    int    op;      /* código da comparação (CMP)       */
    No    *no;      /* nó da árvore                     */
}

/* Tokens */
%token <num>   NUM
%token <texto> ID STRING
%token <op>    CMP
%token IF PRINT SQRT POW
%token FIM_LINHA
%token INVALIDO

/* Tipos dos não-terminais */
%type <no> comando simples exp args lista arg

/* Precedência (da menor para a maior) */
%nonassoc CMP
%left '+' '-'
%left '*' '/' '%'
%precedence NEG        /* menos unário: -x */
%right '^'             /* potência: 2^3^2 = 2^(3^2) */

/* Libera memória dos valores descartados na recuperação de erros */
%destructor { free($$); }    <texto>
%destructor { liberar($$); } <no>

%%

programa
    : %empty
    | programa linha
    ;

linha
    : FIM_LINHA                          { /* linha em branco */ }
    | comando FIM_LINHA                  { executar($1); liberar($1); }
    | error FIM_LINHA                    { yyerrok; erro_lexico = 0; }
    ;

comando
    : simples                            { $$ = $1; }
    | IF exp dois_pontos quebras simples { $$ = novo_if($2, $5); }
    ;

/* "if x > 3:" também é aceito (os dois-pontos são opcionais) */
dois_pontos
    : %empty
    | ':'
    ;

/* permite que o comando do if fique na(s) linha(s) seguinte(s) */
quebras
    : %empty
    | quebras FIM_LINHA
    ;

/* Únicos comandos permitidos dentro do if: atribuição e print */
simples
    : ID '=' exp                         { $$ = novo_atrib($1, $3); }
    | PRINT args                         { $$ = novo_print($2); }
    ;

/* Lista de argumentos do print: zero ou mais, separados por vírgula */
args
    : %empty                             { $$ = NULL; }
    | lista                              { $$ = $1; }
    ;

lista
    : arg                                { $$ = $1; }
    | lista ',' arg                      { $$ = anexar_arg($1, $3); }
    ;

arg
    : STRING                             { $$ = novo_texto($1); }
    | exp                                { $$ = $1; }
    ;

exp
    : exp CMP exp                        { $$ = novo_cmp($2, $1, $3); }
    | exp '+' exp                        { $$ = novo_op('+', $1, $3); }
    | exp '-' exp                        { $$ = novo_op('-', $1, $3); }
    | exp '*' exp                        { $$ = novo_op('*', $1, $3); }
    | exp '/' exp                        { $$ = novo_op('/', $1, $3); }
    | exp '%' exp                        { $$ = novo_op('%', $1, $3); }
    | exp '^' exp                        { $$ = novo_op('^', $1, $3); }
    | '-' exp %prec NEG                  { $$ = novo_neg($2); }
    | '(' exp ')'                        { $$ = $2; }
    | SQRT '(' exp ')'                   { $$ = novo_sqrt($3); }
    | POW '(' exp ',' exp ')'            { $$ = novo_pow($3, $5); }
    | NUM                                { $$ = novo_num($1); }
    | ID                                 { $$ = novo_var($1); }
    ;

%%

void yyerror(const char *msg)
{
    (void) msg;
    total_erros++;
    if (erro_lexico)          /* o léxico já mostrou a mensagem */
        return;
    if (yytext == NULL || yytext[0] == '\0' || yytext[0] == '\n')
        fprintf(stderr, "Erro de sintaxe (linha %d): comando incompleto no fim da linha\n",
                linha_token);
    else
        fprintf(stderr, "Erro de sintaxe (linha %d): perto de '%s'\n",
                linha_token, yytext);
}

int main(int argc, char *argv[])
{
    configurar_console();

    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (yyin == NULL) {
            fprintf(stderr, "Não foi possível abrir o arquivo '%s'\n", argv[1]);
            return 1;
        }
    } else {
        yyin = stdin;   /* sem arquivo: lê do teclado */
    }

    yyparse();

    if (yyin != stdin)
        fclose(yyin);
    liberar_tabela();
    return total_erros > 0 ? 1 : 0;
}
