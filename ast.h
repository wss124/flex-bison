/*
 * ast.h - Árvore sintática, tabela de símbolos e execução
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
    NO_VAR,      /* uso de variável: parcial            */
    NO_TEXTO,    /* string literal: "Raiz de 2 ="       */
    NO_OP,       /* operação aritmética: + - * / % ^    */
    NO_NEG,      /* menos unário: -x                    */
    NO_SQRT,     /* função sqrt(x)                      */
    NO_POW,      /* função pow(x, y)                    */

    /* comandos */
    NO_ATRIB,    /* atribuição: x = expr                */
    NO_PRINT     /* print arg1, arg2, ...               */
    
} TipoNo;

typedef struct No {
    TipoNo tipo;
    int op;             /* operador (NO_OP)                             */
    double valor;       /* valor (NO_NUM)                               */
    char *nome;         /* nome da variável ou conteúdo do texto        */
    struct No *esq;     /* filho esquerdo / expressão                   */
    struct No *dir;     /* filho direito                                */
    struct No *prox;    /* próximo argumento na lista do print          */
} No;

/* Construção da árvore */
No *novo_num(double valor);
No *novo_var(char *nome);
No *novo_texto(char *texto);
No *novo_op(int op, No *esq, No *dir);
No *novo_neg(No *expr);
No *novo_sqrt(No *expr);
No *novo_pow(No *base, No *expoente);
No *novo_atrib(char *nome, No *expr);
No *novo_print(No *expr);
No *novo_print(No *args);
No *anexar_arg(No *lista, No *arg);

/* Execução e liberação */
void executar(No *comando);
void liberar(No *no);
void configurar_console(void);

/* Tabela de símbolos */
void liberar_tabela(void);

/* Funções do Flex/Bison usadas em mais de um arquivo */
int yylex(void);
void yyerror(const char *msg);

#endif