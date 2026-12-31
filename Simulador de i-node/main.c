#include "disco.h"
#include "inode.h"
#include "diretorio.h"
#include "comandos.h"
#include "relatorios.h"
#include "exemplo.h"

void ajuda(){
	printf("ls [-l] [diretorio]           lista o diretorio, com -l mostra os atributos\n");
	printf("cd diretorio                  muda de diretorio, aceita . .. e caminho com /\n");
	printf("mkdir nome                    cria um diretorio, ja com dois arquivos\n");
	printf("rmdir nome                    remove um diretorio vazio\n");
	printf("touch nome bytes              cria um arquivo\n");
	printf("rm nome                       remove um arquivo\n");
	printf("vi nome                       visualiza um arquivo\n");
	printf("chmod +ugo rwx nome           da permissoes, com - tira\n");
	printf("link -h origem nome           cria um link fisico\n");
	printf("link -s origem nome           cria um link simbolico\n");
	printf("unlink -h nome                remove um link fisico\n");
	printf("unlink -s nome                remove um link simbolico\n");
	printf("bad numero                    marca um bloco como defeituoso\n");
	printf("df                            espaco livre e ocupado\n");
	printf("rel                           lista os relatorios\n");
	printf("exit                          sai\n");
}

//quem executa e sempre o processo filho
void executar(char linha[]){
	char comando[TF_LINHA], p1[TF_LINHA], p2[TF_LINHA], p3[TF_LINHA];
	int qtde;
	
	p1[0] = p2[0] = p3[0] = '\0';
	qtde = sscanf(linha, "%s %s %s %s", comando, p1, p2, p3) - 1;
	
	if(strcmp(comando, "ls") == 0){
		if(strcmp(p1, "-l") == 0)
			ls(1, p2);
		else
			ls(0, p1);
	}
	else if(strcmp(comando, "df") == 0)
		df();
	else if(strcmp(comando, "rel") == 0){
		if(p1[0]=='1' && qtde<2)
			erro("rel", "faltou o nome do arquivo");
		else
			relatorio(p1, p2);
	}
	else if(strcmp(comando, "help") == 0)
		ajuda();
	else if(strcmp(comando, "cd")==0 && qtde==1)
		cd(p1);
	else if(strcmp(comando, "mkdir")==0 && qtde==1)
		criarPasta(p1);
	else if(strcmp(comando, "rmdir")==0 && qtde==1)
		removerPasta(p1);
	else if(strcmp(comando, "rm")==0 && qtde==1)
		rm(p1);
	else if(strcmp(comando, "vi")==0 && qtde==1)
		vi(p1);
	else if(strcmp(comando, "bad")==0 && qtde==1)
		bad(p1);
	else if(strcmp(comando, "touch")==0 && qtde==2)
		touch(p1, p2);
	else if(strcmp(comando, "chmod")==0 && qtde==3)
		mudarPermissao(p1, p2, p3);
	else if(strcmp(comando, "link")==0 && qtde==3 && strcmp(p1, "-h")==0)
		linkFisico(p2, p3);
	else if(strcmp(comando, "link")==0 && qtde==3 && strcmp(p1, "-s")==0)
		linkSimbolico(p2, p3);
	else if(strcmp(comando, "unlink")==0 && qtde==2 && (strcmp(p1, "-h")==0 || strcmp(p1, "-s")==0))
		removerLink(p1, p2);
	else
		erro(comando, "comando invalido, digite help para ver como usar");
}

//devolve 0 quando acaba a entrada
char lerLinha(char linha[]){
	int i;
	
	fflush(stdout);
	if(fgets(linha, TF_LINHA, stdin) == NULL)
		return 0;
	i = strlen(linha);
	if(linha[i-1] == '\n')
		linha[i-1] = '\0';
	else{
		//linha maior que o vetor, joga fora o resto
		while(i!='\n' && i!=EOF){
			i = getchar();
		}
	}
	return 1;
}

void prepararDisco(){
	char linha[TF_LINHA], op;
	int qtde;
	
	printf("Simulador de sistema de arquivos com inode\n\n");
	printf("1 - Disco vazio\n");
	printf("2 - Disco de exemplo\n");
	printf("3 - Continuar com o ultimo disco\n");
	printf("Opcao: ");
	op = '1';
	if(lerLinha(linha))
		op = linha[0];
	
	if(op!='3' || !lerDisco()){
		if(op == '3')
			printf("Nao tem nenhum disco gravado, vai ser criado um vazio\n");
		printf("Quantidade de blocos (ENTER = 1000): ");
		qtde = 1000;
		if(lerLinha(linha) && ehNumero(linha))
			qtde = atoi(linha);
		if(qtde > MAX_BLOCOS)
			qtde = MAX_BLOCOS;
		if(qtde < 20)
			qtde = 20;
		if(op=='2' && qtde<80)
			qtde = 80;
		
		limparDisco(qtde);
		if(op == '2')
			carregarExemplo();
		else{
			disco.raiz = criarDiretorio(-1);
			disco.atual = disco.raiz;
		}
		gravarDisco();
	}
	printf("\nDisco com %d blocos de %d bytes, digite help para ver os comandos\n\n", disco.tl, TAM_BLOCO);
}

int main(void){
	char linha[TF_LINHA], comando[TF_LINHA], caminho[TF_CAMINHO];
	char continua;
	int pid;
	
	setbuf(stdin, NULL); //para o filho nao herdar o que o pai leu adiantado
	srand(time(NULL));
	prepararDisco();
	
	do{
		caminhoDiretorio(disco.atual, caminho);
		cor(32);
		printf("%s@%s", USUARIO, GRUPO);
		cor(0);
		printf(":%s$ ", caminho);
		
		comando[0] = '\0';
		continua = lerLinha(linha);
		if(continua){
			sscanf(linha, "%s", comando);
			continua = strcmp(comando, "exit")!=0;
		}
		
		if(continua && comando[0]!='\0'){
			fflush(stdout);
			pid = fork();
			if(pid == 0){
				//filho: executa o comando, grava o disco e termina
				srand(time(NULL)+getpid());
				executar(linha);
				gravarDisco();
				exit(0);
			}
			if(pid < 0)
				erro("fork", "nao foi possivel criar o processo");
			else{
				//pai: espera o filho e pega o disco que ele deixou
				wait(NULL);
				lerDisco();
				cor(90);
				printf("[processo %d criou o %d e esperou ele terminar]\n", getpid(), pid);
				cor(0);
			}
		}
	}while(continua);
	
	return 0;
}
