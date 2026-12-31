/*
 *  Algoritmo de DEKKER - 2 processos
 *  Exclusao mutua com fork() + porteiro.
 *
 *
 *  Vetor compartilhado:
 *    flag[0] - intencao do P0 (pai)
 *    flag[1] - intencao do P1 (filho)
 *    flag[2] - turn (de quem e a vez no desempate; 0 ou 1)
 *    flag[3] - contador (recurso compartilhado)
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

int main (void) {
    int shmid, i;

    /* segmento compartilhado: flag[0..1] + turn em flag[2] + contador em flag[3] */
    shmid = shmget (IPC_PRIVATE, 4*sizeof(int), IPC_CREAT | 0644);
    flag = (volatile int*) shmat (shmid, NULL, 0);

    flag[0] = 0;   /* intencao P0 */
    flag[1] = 0;   /* intencao P1 */
    flag[2] = 0;   /* turn - P0 comeca com a prioridade */
    flag[3] = 0;   /* contador */

    printf("=== ALGORITMO DE DEKKER (2 processos) ===\n");

    if (fork() > 0) {  /* pai = P0 */
        for (i = 0; i < 5; i++) {
            printf("[P0 pid=%d] fora da RC (iter %d)\n", getpid(), i+1);
            sleep(1);

            /* protocolo de entrada (Dekker) */
            flag[0] = 1;
            while (flag[1]) {
                if (flag[2] != 0) {
                    printf("[P0] cedi (turn=%d), espero P1\n", flag[2]);
                    flag[0] = 0;
                    while (flag[2] != 0) { /* busy wait */ }
                    flag[0] = 1;
                }
            }

            /* regiao critica */
            printf("[P0] >>> ENTROU na RC, contador = %d\n", flag[3]);
            flag[3] = flag[3] + 1;
            sleep(1);
            printf("[P0] <<< SAINDO da RC, contador = %d\n", flag[3]);

            /* protocolo de saida */
            flag[2] = 1;
            flag[0] = 0;
        }
        wait(NULL);

        printf("\n=== FIM ===\n");
        printf("Contador final = %d (esperado = 10)\n", flag[3]);
    }
    else {  /* filho = P1 */
        for (i = 0; i < 5; i++) {
            printf("[P1 pid=%d] fora da RC (iter %d)\n", getpid(), i+1);
            sleep(1);

            flag[1] = 1;
            while (flag[0]) {
                if (flag[2] != 1) {
                    printf("[P1] cedi (turn=%d), espero P0\n", flag[2]);
                    flag[1] = 0;
                    while (flag[2] != 1) { /* busy wait */ }
                    flag[1] = 1;
                }
            }

            printf("[P1] >>> ENTROU na RC, contador = %d\n", flag[3]);
            flag[3] = flag[3] + 1;
            sleep(1);
            printf("[P1] <<< SAINDO da RC, contador = %d\n", flag[3]);

            flag[2] = 0;
            flag[1] = 0;
        }
        exit(0);
    }

    shmdt((void*) flag);
    shmctl(shmid, IPC_RMID, NULL);
    return 0;
}
