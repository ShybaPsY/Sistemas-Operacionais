#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define QUANTUM 10
#define TEMPO_LIMITE 1500 /* depois disso ninguem mais cria filhos e as filas terminam */

/* Estrutura do Bloco de Controle de Processo (PCB) */
typedef struct PCB {
    int id;
    int parent_id; /* -1 se for processo raiz */
    struct PCB* pai; /* NULL se for processo raiz */
    int esperando_filhos; /* 1 se esta na fila do WAIT */
    int inicio_espera; /* quando entrou na fila de espera */
    int tempo_total;
    int tempo_restante;
    
    /* Estatisticas exigidas no final */
    int tempo_bloqueado;
    int alternancias_pronto_execucao;
    int qtd_filhos_criados;
    int filhos_ativos;
    int tempo_espera_filhos;
    int tempo_chegada;
    int tempo_finalizacao;
} PCB;

/* Estrutura do No para as Filas */
typedef struct No {
    PCB* pcb;
    struct No* prox;
} No;

/* Estrutura da Fila (FIFO) */
typedef struct Fila {
    No* inicio;
    No* fim;
} Fila;

/* Variaveis Globais de Simulacao */
int tempo_sistema = 0;
int contador_ids = 1;
int processos_finalizados_count = 0;
int processos_bloqueados_count = 0;
int total_tempo_bloqueio = 0;

/* Funcoes de Fila (Modulos solicitados) */
void inicializar_fila(Fila* f) {
    f->inicio = NULL;
    f->fim = NULL;
}

int fila_vazia(Fila* f) {
    return f->inicio == NULL;
}

/* Modulo: Incluir novos processos na Fila de Prontos */
void enfileirar(Fila* f, PCB* pcb) {
    No* novo = (No*)malloc(sizeof(No));
    novo->pcb = pcb;
    novo->prox = NULL;
    if (fila_vazia(f)) {
        f->inicio = novo;
    } else {
        f->fim->prox = novo;
    }
    f->fim = novo;
}

/* Modulo: Retirar um processo da Fila (Prontos ou Espera) */
PCB* desenfileirar(Fila* f) {
    No* temp;
    PCB* pcb;
    if (fila_vazia(f)) return NULL;
    
    temp = f->inicio;
    pcb = temp->pcb;
    f->inicio = f->inicio->prox;
    
    if (f->inicio == NULL) f->fim = NULL;
    free(temp);
    return pcb;
}

/* Tira um processo do meio da fila, usado quando o pai sai do WAIT */
void remover_da_fila(Fila* f, PCB* pcb) {
    No* atual = f->inicio;
    No* ant = NULL;
    
    while (atual != NULL && atual->pcb != pcb) {
        ant = atual;
        atual = atual->prox;
    }
    if (atual != NULL) {
        if (ant == NULL) {
            f->inicio = atual->prox;
        } else {
            ant->prox = atual->prox;
        }
        if (atual == f->fim) {
            f->fim = ant;
        }
        free(atual);
    }
}

/* Criacao de um novo processo */
PCB* criar_processo(PCB* pai) {
    PCB* p = (PCB*)malloc(sizeof(PCB));
    p->id = contador_ids++;
    p->parent_id = pai != NULL ? pai->id : -1;
    p->pai = pai;
    p->esperando_filhos = 0;
    p->inicio_espera = 0;
    p->tempo_total = (rand() % 40) + 10; /* Tempo aleatorio entre 10 e 50 */
    p->tempo_restante = p->tempo_total;
    p->tempo_bloqueado = 0;
    p->alternancias_pronto_execucao = 0;
    p->qtd_filhos_criados = 0;
    p->filhos_ativos = 0;
    p->tempo_espera_filhos = 0;
    p->tempo_chegada = tempo_sistema;
    p->tempo_finalizacao = 0;
    return p;
}

int main() {
    int i;
    float media_bloqueio;
    int qtd_alternancias_puras;
    PCB* processos_finalizados[1000]; /* Aumentado para suportar muitos filhos */
    Fila fila_prontos, fila_espera, fila_espera_filho;

    srand((unsigned int)time(NULL));
    
    inicializar_fila(&fila_prontos);
    inicializar_fila(&fila_espera);
    inicializar_fila(&fila_espera_filho);

    /* Criar processos iniciais */
    for(i = 0; i < 3; i++) {
        enfileirar(&fila_prontos, criar_processo(NULL));
    }

    printf("--- INICIO DA SIMULACAO DE ESCALONAMENTO ---\n\n");

    while(!fila_vazia(&fila_prontos) || !fila_vazia(&fila_espera) || !fila_vazia(&fila_espera_filho)) {
        
        /* Gerenciar Fila de Espera (I/O generico) - Modulo: Retirar da Espera para Pronto */
        if (!fila_vazia(&fila_espera)) {
            /* Sorteia se o recurso foi liberado (50%% de chance) */
            if (rand() % 100 < 50) {
                PCB* liberado = desenfileirar(&fila_espera);
                liberado->tempo_bloqueado += tempo_sistema - liberado->inicio_espera;
                total_tempo_bloqueio += tempo_sistema - liberado->inicio_espera;
                printf("[Tempo %d] Processo %d desbloqueado (I/O) -> Fila de Prontos.\n", tempo_sistema, liberado->id);
                enfileirar(&fila_prontos, liberado);
            }
        }

        /* Execucao */
        if (!fila_vazia(&fila_prontos)) {
            int tempo_usado = 0;
            int sofreu_interrupcao = 0;
            /* Modulo: Retirar de Prontos para Execucao */
            PCB* em_execucao = desenfileirar(&fila_prontos);
            printf("\n[Tempo %d] Processo %d entrou em EXECUCAO (Tempo Restante: %d)\n", tempo_sistema, em_execucao->id, em_execucao->tempo_restante);

            /* Executa ate o limite do Quantum (10) */
            while (tempo_usado < QUANTUM && em_execucao->tempo_restante > 0) {
                em_execucao->tempo_restante--;
                tempo_usado++;
                tempo_sistema++;

                /* Sorteio para criar filho (Fork) */
                if (em_execucao->tempo_restante > 0 && tempo_sistema < TEMPO_LIMITE && rand() % 100 < 5) { /* 5%% de chance */
                    PCB* filho = criar_processo(em_execucao);
                    em_execucao->qtd_filhos_criados++;
                    em_execucao->filhos_ativos++;
                    printf("   -> Processo %d fez FORK! Processo filho %d criado.\n", em_execucao->id, filho->id);
                    enfileirar(&fila_prontos, filho);
                }

                /* Sorteio para WAIT (se tiver filhos ativos) */
                /* Se acabou o tempo dele e ainda tem filho, o WAIT e obrigatorio */
                if (em_execucao->filhos_ativos > 0 && (em_execucao->tempo_restante == 0 || rand() % 100 < 10)) { /* 10%% de chance */
                    printf("   -> Processo %d chamou WAIT. Aguardando filho finalizar...\n", em_execucao->id);
                    em_execucao->esperando_filhos = 1;
                    em_execucao->inicio_espera = tempo_sistema;
                    enfileirar(&fila_espera_filho, em_execucao);
                    sofreu_interrupcao = 1;
                    break;
                }

                /* Sorteio para necessidade de recurso (Bloqueio) */
                if (em_execucao->tempo_restante > 0 && rand() % 100 < 10) { /* 10%% de chance */
                    printf("   -> Processo %d necessita de recurso! Indo para ESPERA (Bloqueado).\n", em_execucao->id);
                    processos_bloqueados_count++;
                    em_execucao->inicio_espera = tempo_sistema;
                    enfileirar(&fila_espera, em_execucao);
                    sofreu_interrupcao = 1;
                    break;
                }
            }

            /* Analise pos-execucao do ciclo */
            if (em_execucao->tempo_restante == 0 && !sofreu_interrupcao) {
                printf("[Tempo %d] Processo %d FINALIZADO!\n", tempo_sistema, em_execucao->id);
                em_execucao->tempo_finalizacao = tempo_sistema;
                
                /* Protecao contra estouro do vetor */
                if(processos_finalizados_count < 1000) {
                    processos_finalizados[processos_finalizados_count++] = em_execucao;
                }
                
                /* Se for filho de alguem, avisa o pai. Quando todos os filhos terminam ele sai do WAIT */
                if (em_execucao->pai != NULL) {
                    PCB* pai = em_execucao->pai;
                    pai->filhos_ativos--;
                    if (pai->esperando_filhos && pai->filhos_ativos == 0) {
                        printf("   -> Processo Pai %d desbloqueado do WAIT -> Fila de Prontos.\n", pai->id);
                        pai->esperando_filhos = 0;
                        pai->tempo_espera_filhos += tempo_sistema - pai->inicio_espera;
                        remover_da_fila(&fila_espera_filho, pai);
                        enfileirar(&fila_prontos, pai);
                    }
                }
            } else if (!sofreu_interrupcao) {
                /* Voluntario/Tempo de CPU estourou (Quantum) - Volta para Pronto */
                printf("[Tempo %d] Processo %d sofreu preempcao (Fim do Quantum) -> Fila de Prontos.\n", tempo_sistema, em_execucao->id);
                em_execucao->alternancias_pronto_execucao++;
                enfileirar(&fila_prontos, em_execucao);
            }

        } else {
            tempo_sistema++; /* Ociosidade da CPU */
        }
    }

    /* RELATORIO FINAL */
    printf("\n======================================================\n");
    printf("                  RELATORIO FINAL DA SIMULACAO\n");
    printf("======================================================\n");
    printf("1. Qtd de processos finalizados: %d\n", processos_finalizados_count);
    
    media_bloqueio = processos_bloqueados_count > 0 ? (float)total_tempo_bloqueio / processos_bloqueados_count : 0.0;
    printf("2. Qtd de processos bloqueados: %d (Tempo medio de bloqueio: %.2f u.t.)\n", processos_bloqueados_count, media_bloqueio);
    
    qtd_alternancias_puras = 0;
    for(i = 0; i < processos_finalizados_count; i++) {
        if(processos_finalizados[i]->alternancias_pronto_execucao > 0 && processos_finalizados[i]->tempo_bloqueado == 0) {
            qtd_alternancias_puras++;
        }
    }
    printf("3. Processos que alternaram (Execucao <-> Pronto) sem nunca bloquear: %d\n", qtd_alternancias_puras);
    printf("------------------------------------------------------\n");
    printf("Detalhes por Processo:\n");
    for(i = 0; i < processos_finalizados_count; i++) {
        PCB* p = processos_finalizados[i];
        int tempo_vida_total = p->tempo_finalizacao - p->tempo_chegada;
        printf("Processo PID: %d\n", p->id);
        printf("   Tempo total de vida (exec + espera + block): %d u.t.\n", tempo_vida_total);
        printf("   Filhos criados: %d\n", p->qtd_filhos_criados);
        printf("   Tempo bloqueado esperando filhos (WAIT): %d u.t.\n", p->tempo_espera_filhos);
        free(p); /* Liberando memoria do PCB */
    }
    
    return 0;
}
