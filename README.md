# Sistemas Operacionais

Trabalhos da matéria de Sistemas Operacionais. Os programas em C usam `fork` e memória compartilhada, então precisam de Linux (ou WSL).

## Simulador de i-node

Um prompt parecido com o do Linux que simula um disco dividido em blocos, com i-nodes, diretórios e links.

```
gcc main.c -o inode
./inode
```

Tudo fica dentro do vetor de blocos do disco, sem nenhum ponteiro: um bloco aponta para o outro pelo número. O i-node principal tem 5 ponteiros diretos, um indireto simples, um duplo e um triplo, e quando o arquivo passa disso o último ponteiro leva a outro i-node principal. Os blocos livres ficam em uma pilha e saem em ordem aleatória.

Cada comando roda em um processo filho criado com `fork`. O filho grava o disco no arquivo `disco.dat` e o pai lê de novo depois do `wait`.

Comandos: `ls`, `ls -l`, `cd`, `mkdir`, `rmdir`, `touch`, `rm`, `vi`, `chmod`, `link`, `unlink`, `bad`, `df` e `rel`, que mostra os relatórios (blocos de um arquivo, maior arquivo possível, arquivos corrompidos, blocos perdidos, mapa do disco, árvore, i-nodes e links). O `help` explica cada um.

## Ciclo de vida de processos

`escalonador.c` simula um escalonador Round Robin com filas de prontos, de espera por recurso e de espera por filhos. No final mostra os tempos de cada processo.

## Exclusão mútua

Processos criados com `fork` disputando um contador em memória compartilhada.

| Arquivo | Algoritmo |
|---|---|
| `quinta_tentativa.c` | vetor de intenção, com cortesia mútua |
| `dekker_2.c` | Dekker para 2 processos |
| `dekker_3.c` | Dekker generalizado para 3 processos |
| `teste_mesa.txt` | teste de mesa dos três |

## Jantar dos filósofos

Cinco threads em Java e um monitor com `synchronized`, `wait` e `notifyAll`. Cada filósofo só pega os garfos quando os dois estão livres.
