/*
 * ast.c - Construção da árvore, tabela de símbolos e execução dos comandos
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>   /* SetConsoleOutputCP */
#endif
#include "ast.h"

/* ------------------------------------------------------------------ */
/* Tabela de símbolos: lista encadeada simples de variáveis            */
/* ------------------------------------------------------------------ */

typedef struct Simbolo {
    char *nome;
    double valor;
    struct Simbolo *prox;
} Simbolo;

static Simbolo *tabela = NULL;

static Simbolo *buscar(const char *nome)
{
    for (Simbolo *s = tabela; s != NULL; s = s->prox)
        if (strcmp(s->nome, nome) == 0)
            return s;
    return NULL;
}

static void definir(const char *nome, double valor)
{
    Simbolo *s = buscar(nome);
    if (s == NULL) {                   /* primeira atribuição: cria a variável */
        s = malloc(sizeof(Simbolo));
        s->nome = strdup(nome);
        s->prox = tabela;
        tabela = s;
    }
    s->valor = valor;
}

void liberar_tabela(void)
{
    while (tabela != NULL) {
        Simbolo *s = tabela;
        tabela = tabela->prox;
        free(s->nome);
        free(s);
    }
}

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
No *novo_var(char *nome)            { No *n = novo_no(NO_VAR);   n->nome = nome;   return n; }
No *novo_texto(char *texto)         { No *n = novo_no(NO_TEXTO); n->nome = texto;  return n; }
No *novo_neg(No *expr)              { No *n = novo_no(NO_NEG);   n->esq = expr;    return n; }
No *novo_sqrt(No *expr)             { No *n = novo_no(NO_SQRT);  n->esq = expr;    return n; }
No *novo_print(No *args)            { No *n = novo_no(NO_PRINT); n->esq = args;    return n; }

No *novo_op(int op, No *esq, No *dir)
{
    No *n = novo_no(NO_OP);
    n->op = op; n->esq = esq; n->dir = dir;
    return n;
}

No *novo_cmp(int op, No *esq, No *dir)
{
    No *n = novo_no(NO_CMP);
    n->op = op; n->esq = esq; n->dir = dir;
    return n;
}

No *novo_pow(No *base, No *expoente)
{
    No *n = novo_no(NO_POW);
    n->esq = base; n->dir = expoente;
    return n;
}

No *novo_atrib(char *nome, No *expr)
{
    No *n = novo_no(NO_ATRIB);
    n->nome = nome; n->esq = expr;
    return n;
}

No *novo_if(No *cond, No *comando)
{
    No *n = novo_no(NO_IF);
    n->esq = cond; n->dir = comando;
    return n;
}

/* Coloca "arg" no fim da lista de argumentos do print */
No *anexar_arg(No *lista, No *arg)
{
    if (lista == NULL)
        return arg;
    No *p = lista;
    while (p->prox != NULL)
        p = p->prox;
    p->prox = arg;
    return lista;
}

void liberar(No *n)
{
    if (n == NULL)
        return;
    liberar(n->esq);
    liberar(n->dir);
    liberar(n->prox);
    free(n->nome);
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
        fprintf(stderr, "Erro de execução (linha %d): %s%s\n",
                linha_token, msg, detalhe ? detalhe : "");
    erro_execucao = 1;
}

static double avaliar(No *n)
{
    double a, b;

    switch (n->tipo) {
    case NO_NUM:
        return n->valor;

    case NO_VAR: {
        Simbolo *s = buscar(n->nome);
        if (s == NULL) {
            erro("variável não definida: ", n->nome);
            return 0;
        }
        return s->valor;
    }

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

    case NO_CMP:
        a = avaliar(n->esq);
        b = avaliar(n->dir);
        switch (n->op) {
        case CMP_MAIOR:    return a >  b;
        case CMP_MENOR:    return a <  b;
        case CMP_MAIOR_IG: return a >= b;
        case CMP_MENOR_IG: return a <= b;
        case CMP_IGUAL:    return a == b;
        case CMP_DIF:      return a != b;
        }
        break;

    case NO_SQRT:
        a = avaliar(n->esq);
        if (a < 0) { erro("sqrt de número negativo", NULL); return 0; }
        return sqrt(a);

    case NO_POW:
        return pow(avaliar(n->esq), avaliar(n->dir));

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

static void executar_print(No *args)
{
    /* 1ª passada: avalia tudo antes de imprimir, para não deixar
       uma linha pela metade quando algum argumento dá erro */
    int qtd = 0;
    for (No *a = args; a != NULL; a = a->prox)
        qtd++;

    double *valores = calloc(qtd > 0 ? qtd : 1, sizeof(double));
    int i = 0;
    for (No *a = args; a != NULL; a = a->prox, i++) {
        if (a->tipo == NO_TEXTO)
            continue;
        /* Palavra solta que não é variável (ex.: print aprovado) é
           impressa como texto, como no exemplo do enunciado */
        if (a->tipo == NO_VAR && buscar(a->nome) == NULL)
            continue;
        valores[i] = avaliar(a);
    }

    /* 2ª passada: imprime os argumentos separados por espaço */
    if (!erro_execucao) {
        i = 0;
        for (No *a = args; a != NULL; a = a->prox, i++) {
            if (i > 0)
                putchar(' ');
            if (a->tipo == NO_TEXTO)
                fputs(a->nome, stdout);
            else if (a->tipo == NO_VAR && buscar(a->nome) == NULL)
                fputs(a->nome, stdout);
            else
                imprimir_numero(valores[i]);
        }
        putchar('\n');
    }
    free(valores);
}

static void executar_comando(No *c)
{
    switch (c->tipo) {
    case NO_ATRIB: {
        double v = avaliar(c->esq);
        if (!erro_execucao)
            definir(c->nome, v);
        break;
    }
    case NO_PRINT:
        executar_print(c->esq);
        break;
    case NO_IF:
        /* só executa o comando se a condição for verdadeira (diferente de 0) */
        if (avaliar(c->esq) != 0 && !erro_execucao)
            executar_comando(c->dir);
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

/* No Windows, faz o terminal mostrar os acentos (UTF-8) corretamente */
void configurar_console(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
}
