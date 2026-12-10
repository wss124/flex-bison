# Trabalho Prático III – Construção de uma Linguagem de Programação com Flex e Bison

**Disciplina:** Compiladores – UESPI
**Aluno:** Wellyson dos Santos

Interpretador de uma linguagem simples, feito com **Flex** (análise léxica) e **Bison** (análise sintática), em C.
A linguagem tem variáveis, operações matemáticas, condicional `if`, as funções `sqrt` e `pow` e o comando `print` com vários argumentos.

---

## Como compilar e executar

### Linux / WSL

```bash
sudo apt install flex bison gcc make   # se ainda não tiver
make                                    # compila e gera ./linguagem
./linguagem exemplos/enunciado.txt      # executa um programa
make test                               # executa todos os exemplos
```

### Windows (PowerShell)

Requisitos: **MinGW** (`gcc` e `mingw32-make`) e **WinFlexBison** (`win_flex` e `win_bison`):

```powershell
winget install -e --id WinFlexBison.win_flex_bison
```

No Windows, o Makefile já usa `win_flex` e `win_bison`:

```powershell
mingw32-make
.\linguagem.exe exemplos\enunciado.txt
mingw32-make test
```

Se o `win_bison` acusar que não encontra `data/m4sugar/m4sugar.m4`, coloque a pasta do pacote (em `%LOCALAPPDATA%\Microsoft\WinGet\Packages\WinFlexBison...`) no início do PATH. O programa configura o terminal do Windows para UTF-8, então os acentos aparecem corretamente.

### Sem Makefile (comandos manuais)

```bash
bison -d sintatico.y
flex lexico.l
gcc -o linguagem sintatico.tab.c lex.yy.c ast.c -lm
```

Sem nome de arquivo, o interpretador lê os comandos do teclado (`./linguagem`), executando cada linha ao apertar Enter.

---

## Exemplo (programa do enunciado)

`exemplos/enunciado.txt`:

```python
a = 9
b = 3
c = 7

parcial = a + b

if parcial > c
    print aprovado

total = 3

if parcial > 5
    total = total + 1

r = sqrt(2)

print "Raiz de 2 =", r

print pow(r, 2)
```

Saída:

```
aprovado
Raiz de 2 = 1.414213562
2
```

---

## A linguagem

| Recurso | Exemplo | Observação |
|---|---|---|
| Atribuição | `x = 10` | A variável é criada na primeira atribuição |
| Operações | `+ - * / % ^` | `%` é o resto da divisão e `^` a potência |
| Parênteses | `(a + b) * 2` | |
| Menos unário | `-x` | |
| Comparações | `> < >= <= == !=` | Resultado 1 (verdadeiro) ou 0 (falso) |
| Funções | `sqrt(x)`, `pow(x, y)` | Podem ser usadas dentro de qualquer expressão |
| Impressão | `print "x =", x, x * 2` | Quantidade indefinida de argumentos, separados por vírgula |
| Condicional | `if x > 5` + comando | Executa o comando só se a condição for verdadeira |
| Comentário | `# texto` | Vai até o fim da linha |

### Regras

- **Cada linha é um comando.** O fim da linha encerra o comando.
- **`if`**: avalia a condição e executa **um** comando, que pode ficar na linha de baixo (indentado ou não) ou na mesma linha. Os dois-pontos são opcionais: `if x > 2: print "ok"`.
- Dentro do `if` só são aceitos **atribuição** e **print**, como pede o enunciado. Não há `else`, `else if`, laços nem classes.
- **`print`** imprime os argumentos separados por espaço e pula a linha no final. Aceita textos entre aspas (com `\n`, `\t`, `\"`), variáveis e expressões. `print` sozinho imprime uma linha em branco.
- Os números são de ponto flutuante (`double`). Inteiros aparecem sem casas decimais (`9`, não `9.000000`).

### Decisão sobre `print aprovado`

No exemplo do enunciado, `aprovado` aparece sem aspas e não é uma variável definida. Para o exemplo funcionar como esperado, uma **palavra solta no `print` que não é variável é impressa como texto**. Se `aprovado` tiver recebido um valor antes, o `print` mostra o valor da variável. Dentro de expressões (por exemplo `print y + 1`), usar uma variável não definida continua sendo erro.

### Tratamento de erros

O interpretador mostra o erro com o número da linha e **continua executando** as linhas seguintes:

```
Erro de execução (linha 3): variável não definida: y
Erro de execução (linha 4): divisão por zero
Erro de execução (linha 5): sqrt de número negativo
Erro de sintaxe (linha 6): comando incompleto no fim da linha
Erro léxico (linha 7): string não fechada
Erro léxico (linha 8): caractere inválido '$'
```

---

## Estrutura do projeto

```
├── lexico.l        Analisador léxico (Flex): números, identificadores, strings,
│                   operadores, palavras reservadas (if, print, sqrt, pow) e fim de linha
├── sintatico.y     Gramática (Bison), precedência dos operadores e função main
├── ast.h / ast.c   Árvore sintática, tabela de símbolos (variáveis) e execução
├── Makefile        Compilação, execução e testes
└── exemplos/       Programas de teste de cada funcionalidade
    ├── enunciado.txt             exemplo do enunciado
    ├── variaveis_operacoes.txt   variáveis, operadores e precedência
    ├── condicionais.txt          if com atribuição e print, todas as comparações
    ├── funcoes.txt               sqrt e pow
    ├── print.txt                 print com vários argumentos
    └── erros.txt                 mensagens de erro
```

### Como funciona

1. O **Flex** (`lexico.l`) quebra o texto em tokens: `NUM`, `ID`, `STRING`, `CMP`, `IF`, `PRINT`, `SQRT`, `POW`, `FIM_LINHA` e os operadores de um caractere. Espaços, tabs, `\r` (arquivos do Windows) e comentários são ignorados.
2. O **Bison** (`sintatico.y`) verifica se a sequência de tokens segue a gramática. A precedência é declarada com `%left`/`%right`, do menor para o maior: comparações → `+ -` → `* / %` → menos unário → `^`.
3. As **ações semânticas** montam uma pequena árvore para cada comando (`ast.c`). Quando o comando termina (fim da linha), ele é **executado** e a árvore é liberada.
4. Montar a árvore antes de executar é o que permite o `if`: a condição é avaliada primeiro e o comando só é executado se ela for diferente de zero.
5. As variáveis ficam numa **tabela de símbolos** (lista encadeada com nome e valor).

### Gramática (resumida)

```
programa   → programa linha | ε
linha      → FIM_LINHA | comando FIM_LINHA | error FIM_LINHA
comando    → simples | IF exp dois_pontos quebras simples
simples    → ID '=' exp | PRINT args
args       → lista | ε
lista      → lista ',' arg | arg
arg        → STRING | exp
exp        → exp CMP exp | exp '+' exp | exp '-' exp | exp '*' exp
           | exp '/' exp | exp '%' exp | exp '^' exp | '-' exp | '(' exp ')'
           | SQRT '(' exp ')' | POW '(' exp ',' exp ')' | NUM | ID
```
