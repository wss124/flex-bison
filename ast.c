/*
 * ast.c - Construção da árvore e execução dos comandos
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ast.h"

/* ------------------------------------------------------------------ */
/* Construção dos nós                                                  */
/* ------------------------------------------------------------------ */

static No *novo_no(TipoNo tipo)
{
    No *n = calloc(1, sizeof(No));
    if (n == NULL) {
        fprintf(stderr, "Erro: memória insuficiente\n");
        exit(1);
    }
    n->tipo = tipo;
    return n;
}

No *novo_num(double valor)          { No *n = novo_no(NO_NUM);   n->valor = valor; return n; }
No *novo_neg(No *expr)              { No *n = novo_no(NO_NEG);   n->esq = expr;    return n; }
No *novo_print(No *expr)            { No *n = novo_no(NO_PRINT); n->esq = expr;    return n; }

No *novo_op(int op, No *esq, No *dir)
{
    No *n = novo_no(NO_OP);
    n->op = op; n->esq = esq; n->dir = dir;
    return n;
}

void liberar(No *n)
{
    if (n == NULL)
        return;
    liberar(n->esq);
    liberar(n->dir);
    free(n);
}

/* ------------------------------------------------------------------ */
/* Avaliação das expressões                                            */
/* ------------------------------------------------------------------ */

/* Fica 1 quando acontece um erro durante a execução do comando atual */
static int erro_execucao = 0;

static void erro(const char *msg, const char *detalhe)
{
    if (!erro_execucao)   /* mostra só o primeiro erro de cada comando */
        fprintf(stderr, "Erro de execução: %s%s\n",
                msg, detalhe ? detalhe : "");
    erro_execucao = 1;
}

static double avaliar(No *n)
{
    double a, b;

    switch (n->tipo) {
    case NO_NUM:
        return n->valor;

    case NO_NEG:
        return -avaliar(n->esq);

    case NO_OP:
        a = avaliar(n->esq);
        b = avaliar(n->dir);
        switch (n->op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/':
            if (b == 0) { erro("divisão por zero", NULL); return 0; }
            return a / b;
        case '%':
            if (b == 0) { erro("resto de divisão por zero", NULL); return 0; }
            return fmod(a, b);
        case '^':
            return pow(a, b);
        }
        break;

    default:
        break;
    }

    erro("expressão inválida", NULL);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Execução dos comandos                                               */
/* ------------------------------------------------------------------ */

static void imprimir_numero(double v)
{
    if (v == 0) v = 0;           /* evita imprimir "-0" */
    printf("%.10g", v);          /* 9 -> "9", sqrt(2) -> "1.414213562" */
}

static void executar_print(No *expr)
{
    double v = avaliar(expr);
    if (!erro_execucao) {
        imprimir_numero(v);
        putchar('\n');
    }
}

static void executar_comando(No *c)
{
    switch (c->tipo) {
    case NO_PRINT:
        executar_print(c->esq);
        break;
    default:
        break;
    }
}

void executar(No *c)
{
    erro_execucao = 0;
    executar_comando(c);
    fflush(stdout);
}