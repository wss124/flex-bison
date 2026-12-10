# Makefile - Trabalho Prático III (Flex + Bison)
#
# Uso:
#   make          compila
#   make run      executa o exemplo do enunciado
#   make test     executa todos os exemplos da pasta exemplos/
#   make clean    apaga os arquivos gerados
#
# No Windows com win_flex_bison:
#   mingw32-make FLEX=win_flex BISON=win_bison

CC     = gcc
CFLAGS ?= -Wall

ALVO   = linguagem

ifeq ($(OS),Windows_NT)
    FLEX  ?= win_flex
    BISON ?= win_bison
    EXE = $(ALVO).exe
    RM  = del /Q
    RUN = $(EXE)
else
    FLEX  ?= flex
    BISON ?= bison
    EXE = $(ALVO)
    RM  = rm -f
    RUN = ./$(EXE)
endif

all: $(EXE)

$(EXE): sintatico.tab.c lex.yy.c ast.c ast.h
	$(CC) $(CFLAGS) -o $(EXE) sintatico.tab.c lex.yy.c ast.c -lm

sintatico.tab.c sintatico.tab.h: sintatico.y
	$(BISON) -d sintatico.y

lex.yy.c: lexico.l sintatico.tab.h
	$(FLEX) lexico.l

run: $(EXE)
	$(RUN) exemplos/enunciado.txt

test: $(EXE)
	$(RUN) exemplos/enunciado.txt
	$(RUN) exemplos/variaveis_operacoes.txt
	$(RUN) exemplos/condicionais.txt
	$(RUN) exemplos/funcoes.txt
	$(RUN) exemplos/print.txt
	-$(RUN) exemplos/erros.txt

clean:
	-$(RM) $(EXE) sintatico.tab.c sintatico.tab.h lex.yy.c

.PHONY: all run test clean
