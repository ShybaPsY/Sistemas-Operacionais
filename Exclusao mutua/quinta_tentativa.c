/*
 *  Algoritmo por Vetor de Interrupcao (5a Tentativa)
 *  Exclusao mutua entre 2 processos com fork() + porteiro.
 *
 *
 *  Vetor compartilhado:
 *    flag[0] - intencao do P0 (pai)
 *    flag[1] - intencao do P1 (filho)
 *    flag[2] - contador (recurso compartilhado para teste de EM)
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

    /* cria um segmento de memoria partilhada para o vetor flag de 3 posicoes */
    shmid = shmget (IPC_PRIVATE, 3*sizeof(int), IPC_CREAT | 0644);

    /* aloca o segmento ao vetor flag */
    flag = (volatile int*) shmat (shmid, NULL, 0);

    flag[0] = 0;   /* intencao P0 */
    flag[1] = 0;   /* intencao P1 */
    flag[2] = 0;   /* contador    */

    printf("=== 5a TENTATIVA (Vetor de Intencao) ===\n");

    if (fork() > 0) {  /* pai = P0 */
        for (i = 0; i < 5; i++) {
            printf("[P0 pid=%d] fora da RC (iter %d)\n", getpid(), i+1);
            sleep(1);

            /* protocolo de entrada */
            flag[0] = 1;
            while (flag[1]) {
                printf("[P0] P1 tambem quer entrar, cedo a vez\n");
                flag[0] = 0;
                sleep(1);
                flag[0] = 1;
            }

            /* regiao critica */
            printf("[P0] >>> ENTROU na RC, contador = %d\n", flag[2]);
            flag[2] = flag[2] + 1;
            sleep(1);
            printf("[P0] <<< SAINDO da RC, contador = %d\n", flag[2]);

            /* protocolo de saida */
            flag[0] = 0;
        }
        wait(NULL);

        printf("\n=== FIM ===\n");
        printf("Contador final = %d (esperado = 10)\n", flag[2]);
    }
    else {  /* filho = P1 */
        for (i = 0; i < 5; i++) {
            printf("[P1 pid=%d] fora da RC (iter %d)\n", getpid(), i+1);
            sleep(1);

            flag[1] = 1;
            while (flag[0]) {
                printf("[P1] P0 tambem quer entrar, cedo a vez\n");
                flag[1] = 0;
                sleep(1);
                flag[1] = 1;
            }

            printf("[P1] >>> ENTROU na RC, contador = %d\n", flag[2]);
            flag[2] = flag[2] + 1;
            sleep(1);
            printf("[P1] <<< SAINDO da RC, contador = %d\n", flag[2]);

            flag[1] = 0;
        }
        exit(0);
    }

    shmdt((void*) flag);
    shmctl(shmid, IPC_RMID, NULL);
    return 0;
}
