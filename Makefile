# Makefile - Trabalho Prático III (Flex + Bison)
#
# Uso:
#   make          compila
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

clean:
	-$(RM) $(EXE) sintatico.tab.c sintatico.tab.h lex.yy.c

.PHONY: all clean
