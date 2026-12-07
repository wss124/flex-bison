/*
 * ast.h - Árvore sintática e execução dos comandos
 *
 * O analisador sintático (Bison) monta uma pequena árvore para cada
 * comando lido. Em seguida o comando é executado e a árvore é liberada.
 */
#ifndef AST_H
#define AST_H

/* Tipos de nós da árvore */
typedef enum {
    /* expressões */
    NO_NUM,      /* número literal: 9, 3.14            */
    NO_OP,       /* operação aritmética: + - * / % ^    */
    NO_NEG,      /* menos unário: -x                    */

    /* comandos */
    NO_PRINT     /* print expressão                     */
} TipoNo;

typedef struct No {
    TipoNo tipo;
    int op;             /* operador (NO_OP)                             */
    double valor;       /* valor (NO_NUM)                               */
    struct No *esq;     /* filho esquerdo / expressão                   */
    struct No *dir;     /* filho direito                                */
} No;

/* Construção da árvore */
No *novo_num(double valor);
No *novo_op(int op, No *esq, No *dir);
No *novo_neg(No *expr);
No *novo_print(No *expr);

/* Execução e liberação */
void executar(No *comando);
void liberar(No *no);

/* Funções do Flex/Bison usadas em mais de um arquivo */
int yylex(void);
void yyerror(const char *msg);

#endif