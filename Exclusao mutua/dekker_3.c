/*
 *  Algoritmo de DEKKER GENERALIZADO - 3 processos
 *  Exclusao mutua com fork() + porteiro.
 *
 *
 *  Generalizacao: flag[] com N posicoes,
 *  turn assume valores 0..N-1, condicoes de teste em
 *  TODOS os outros processos. Quem cedeu a vez testa todos de
 *  novo antes de entrar, porque outro pode ter entrado enquanto
 *  ele esperava.
 *
 *  Vetor compartilhado:
 *    flag[0] - intencao do P0 (pai)
 *    flag[1] - intencao do P1 (1o filho)
 *    flag[2] - intencao do P2 (2o filho)
 *    flag[3] - turn (de quem e a vez; 0, 1 ou 2)
 *    flag[4] - contador (recurso compartilhado)
 */

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

volatile int *flag; /* volatile porque outro processo muda o valor */

/* codigo executado por todos os processos, diferenciando pelo id */
void processo (int id) {
    int it, j;
    for (it = 0; it < 4; it++) {
        printf("[P%d pid=%d] fora da RC (iter %d)\n", id, getpid(), it+1);
        sleep(1);

        /* protocolo de entrada */
        flag[id] = 1;
        j = 0;
        while (j < 3) {
            if (j != id && flag[j]) {
                if (flag[3] != id) {
                    printf("[P%d] cedi (turn=%d)\n", id, flag[3]);
                    flag[id] = 0;
                    while (flag[3] != id) {
                        /* busy wait, pega a vez se o dono dela nao quer entrar */
                        if (!flag[flag[3]]) flag[3] = id;
                    }
                    flag[id] = 1;
                    j = 0;
                }
            }
            else j++;
        }

        /* regiao critica */
        printf("[P%d] >>> ENTROU na RC, contador = %d\n", id, flag[4]);
        flag[4] = flag[4] + 1;
        sleep(1);
        printf("[P%d] <<< SAINDO da RC, contador = %d\n", id, flag[4]);

        /* protocolo de saida */
        flag[3] = (id + 1) % 3;
        flag[id] = 0;
    }
}

int main (void) {
    int shmid;
    pid_t pid1, pid2;

    /* segmento compartilhado: flag[0..2] + turn em flag[3] + contador em flag[4] */
    shmid = shmget (IPC_PRIVATE, 5*sizeof(int), IPC_CREAT | 0644);
    flag = (volatile int*) shmat (shmid, NULL, 0);

    flag[0] = 0;   /* intencao P0 */
    flag[1] = 0;   /* intencao P1 */
    flag[2] = 0;   /* intencao P2 */
    flag[3] = 0;   /* turn        */
    flag[4] = 0;   /* contador    */

    printf("=== DEKKER GENERALIZADO (3 processos) ===\n");

    /* cria P1 */
    pid1 = fork();
    if (pid1 == 0) {
        processo(1);
        exit(0);
    }

    /* cria P2 */
    pid2 = fork();
    if (pid2 == 0) {
        processo(2);
        exit(0);
    }

    /* pai = P0 */
    processo(0);

    wait(NULL);
    wait(NULL);

    printf("\n=== FIM ===\n");
    printf("Contador final = %d (esperado = 12)\n", flag[4]);

    shmdt((void*) flag);
    shmctl(shmid, IPC_RMID, NULL);
    return 0;
}
