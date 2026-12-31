#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>

#define MAX_BLOCOS 5000
#define TAM_BLOCO 10	//bytes de cada bloco
#define TF_ENTRADAS 10	//entradas de diretorio em cada bloco
#define TF_PONTEIROS 8	//5 diretos, simples, duplo e triplo
#define TF_NOME 30
#define TF_CAMINHO 200
#define TF_LINHA 250
#define MAX_DIRETO 160	//5 + 5 + 25 + 125, depois disso precisa de outro inode principal

#define USUARIO "aluno"
#define GRUPO "so"

// ESTRUTURAS
//aqui nao tem ponteiro, um bloco aponta para o outro pelo numero dele no vetor
//e -1 quer dizer que nao aponta para nenhum

struct TpInode{
	int nivel;	//0 = principal, 1 = indireto simples, 2 = duplo, 3 = triplo
	char permissao[11];	//ex: -rw-r--r--
	char data[11], hora[6];
	int tamanho;
	char usuario[15], grupo[15];
	int links;	//links fisicos
	int ponteiro[TF_PONTEIROS];
};

struct TpEntrada{
	char nome[TF_NOME];
	int inode;
};

//cada bloco pode guardar um inode, um pedaco de diretorio ou dados
struct TpBloco{
	char tipo;	//F = livre, B = defeituoso, I = inode, A = arquivo
	char conteudo;	//I ou A, nao muda quando o bloco fica defeituoso
	struct TpInode inode;
	struct TpEntrada entrada[TF_ENTRADAS];
	int tl;	//quantas entradas tem no bloco
	char texto[TAM_BLOCO+1];	//caminho guardado no link simbolico
};

struct TpPilha{
	int topo;	//quantos tem na pilha
	int bloco[MAX_BLOCOS];
};

struct TpDisco{
	int tl;	//quantidade de blocos do disco
	int raiz, atual;	//inodes do diretorio raiz e do diretorio em que o usuario esta
	struct TpPilha livres;
	struct TpBloco bloco[MAX_BLOCOS];
};

struct TpDisco disco;

// PILHA DE BLOCOS LIVRES

void empilhar(int num){
	disco.livres.bloco[disco.livres.topo] = num;
	disco.livres.topo++;
}

int desempilhar(){
	disco.livres.topo--;
	return disco.livres.bloco[disco.livres.topo];
}

//troca a posicao escolhida com o topo e desempilha
int retirarPosicao(int pos){
	int aux, topo;
	
	topo = disco.livres.topo-1;
	aux = disco.livres.bloco[pos];
	disco.livres.bloco[pos] = disco.livres.bloco[topo];
	disco.livres.bloco[topo] = aux;
	return desempilhar();
}

//devolve um bloco livre qualquer, sempre aleatorio
int blocoLivre(){
	return retirarPosicao(rand() % disco.livres.topo);
}

//tira da pilha um bloco especifico
void reservarBloco(int num){
	int pos = 0;
	
	while(pos<disco.livres.topo && disco.livres.bloco[pos]!=num){
		pos++;
	}
	if(pos < disco.livres.topo)
		retirarPosicao(pos);
}

//o bloco defeituoso nunca volta para a pilha
void liberarBloco(int num){
	disco.bloco[num].conteudo = '-';
	if(disco.bloco[num].tipo != 'B'){
		disco.bloco[num].tipo = 'F';
		empilhar(num);
	}
}

void limparDisco(int qtde){
	int i;
	
	disco.tl = qtde;
	disco.livres.topo = 0;
	for(i=0; i<qtde; i++){
		disco.bloco[i].tipo = 'F';
		disco.bloco[i].conteudo = '-';
		empilhar(i);
	}
}

// DISCO EM ARQUIVO
//o filho tem uma copia da memoria do pai, o que ele muda o pai nao enxerga
//por isso o filho grava o disco no arquivo e o pai le de novo depois do wait

void gravarDisco(){
	int arq;
	
	arq = open("disco.dat", O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if(arq<0 || write(arq, &disco, sizeof(disco))!=sizeof(disco))
		printf("Nao foi possivel gravar o disco.dat\n");
	if(arq >= 0)
		close(arq);
}

//devolve 0 se nao tem disco gravado
char lerDisco(){
	int arq;
	char ok = 0;
	
	arq = open("disco.dat", O_RDONLY);
	if(arq >= 0){
		if(lseek(arq, 0, SEEK_END) == sizeof(disco)){
			lseek(arq, 0, SEEK_SET);
			ok = read(arq, &disco, sizeof(disco))==sizeof(disco);
		}
		close(arq);
	}
	return ok;
}

// TELA

void cor(int num){
	if(isatty(1))
		printf("\033[%dm", num);
}

void erro(char comando[], char msg[]){
	cor(31);
	printf("%s: %s\n", comando, msg);
	cor(0);
}
