// RELATORIOS

//1 - quantos blocos o arquivo ocupa
void relBlocos(char caminho[]){
	struct TpLista lista;
	int inode;
	
	inode = buscarCaminho(caminho, 0);
	if(inode == -1)
		erro("rel", "arquivo nao encontrado");
	else{
		lista = blocosArquivo(inode);
		printf("%s ocupa %d blocos: %d de inode e %d de dados\n", caminho, lista.tlInode+lista.tlDado,
			lista.tlInode, lista.tlDado);
		mostrarBlocos(inode);
	}
}

//2 - maior arquivo que ainda da para criar no diretorio atual
void relMaior(){
	int livres, dados;
	
	livres = disco.livres.topo - custoEntrada(disco.atual);
	dados = 0;
	while(dados+1+qtdeInodes(dados+1) <= livres){
		dados++;
	}
	if(dados == 0)
		printf("Nao tem espaco para criar mais nenhum arquivo com dados\n");
	else
		printf("O maior arquivo pode ter %d blocos: %d de inode e %d de dados (%d bytes)\n",
			dados+qtdeInodes(dados), qtdeInodes(dados), dados, dados*TAM_BLOCO);
}

//3 - arquivos integros e corrompidos
void relIntegridade(int dir){
	struct TpEntrada entrada;
	char caminho[TF_CAMINHO+TF_NOME+1];
	int i, qtde;
	
	caminhoDiretorio(dir, caminho);
	if(corrompido(dir)){
		cor(31);
		printf("corrompido  %s\n", caminho);
	}
	else
		printf("integro     %s\n", caminho);
	cor(0);
	
	qtde = qtdeEntradas(dir);
	for(i=2; i<qtde; i++){
		entrada = pegarEntrada(dir, i);
		if(tipoArquivo(entrada.inode) == 'd')
			relIntegridade(entrada.inode);
		else{
			caminhoEntrada(dir, entrada.nome, caminho);
			if(corrompido(entrada.inode)){
				cor(31);
				printf("corrompido  %s\n", caminho);
				cor(0);
			}
			else
				printf("integro     %s\n", caminho);
		}
	}
}

//4 - blocos perdidos, estao ocupados mas nenhum arquivo usa
char usado[MAX_BLOCOS];

void marcarUsados(int inode){
	struct TpLista lista;
	int i;
	
	lista = blocosArquivo(inode);
	for(i=0; i<lista.tlInode; i++){
		usado[lista.inode[i]] = 1;
	}
	for(i=0; i<lista.tlDado; i++){
		usado[lista.dado[i]] = 1;
	}
}

void marcarDiretorio(int dir){
	struct TpEntrada entrada;
	int i, qtde;
	
	marcarUsados(dir);
	qtde = qtdeEntradas(dir);
	for(i=2; i<qtde; i++){
		entrada = pegarEntrada(dir, i);
		if(tipoArquivo(entrada.inode) == 'd')
			marcarDiretorio(entrada.inode);
		else
			marcarUsados(entrada.inode);
	}
}

void relPerdidos(){
	int i, qtde = 0;
	
	for(i=0; i<disco.tl; i++){
		usado[i] = 0;
	}
	marcarDiretorio(disco.raiz);
	printf("Blocos perdidos:");
	for(i=0; i<disco.tl; i++){
		if(!usado[i] && disco.bloco[i].tipo!='F' && disco.bloco[i].tipo!='B'){
			printf(" %d", i);
			qtde++;
		}
	}
	printf("\nTotal: %d blocos, %d bytes\n", qtde, qtde*TAM_BLOCO);
}

//5 - todos os blocos do disco
void relDisco(){
	int i;
	
	printf("\t");
	for(i=0; i<20; i++){
		printf("%d ", i%10);
	}
	for(i=0; i<disco.tl; i++){
		if(i%20 == 0)
			printf("\n%d\t", i);
		switch(disco.bloco[i].tipo){
			case 'F': cor(32); break;
			case 'B': cor(31); break;
			case 'I': cor(36); break;
		}
		printf("%c ", disco.bloco[i].tipo);
		cor(0);
	}
	printf("\n");
}

//6 - arvore com os numeros dos blocos
void relArvore(int dir, int nivel){
	struct TpEntrada entrada;
	int i, j, qtde;
	
	if(nivel == 0){
		printf("/ ");
		mostrarBlocos(dir);
	}
	qtde = qtdeEntradas(dir);
	for(i=2; i<qtde; i++){
		entrada = pegarEntrada(dir, i);
		for(j=0; j<nivel; j++){
			printf("|   ");
		}
		printf("|-- ");
		mostrarNome(entrada);
		mostrarBlocos(entrada.inode);
		if(tipoArquivo(entrada.inode) == 'd')
			relArvore(entrada.inode, nivel+1);
	}
}

//7 - todas as estruturas: inodes com os atributos e ponteiros e arquivos de diretorio
void mostrarInodes(int num){
	struct TpLista lista;
	struct TpInode inode;
	int i, p;
	
	lista = blocosArquivo(num);
	for(i=0; i<lista.tlInode; i++){
		inode = disco.bloco[lista.inode[i]].inode;
		printf("  [%d - Inode ", lista.inode[i]);
		switch(inode.nivel){
			case 0: printf("principal]"); break;
			case 1: printf("indireto simples]"); break;
			case 2: printf("indireto duplo]"); break;
			case 3: printf("indireto triplo]"); break;
		}
		if(i == 0)
			printf(" %s %s %s %d bytes %s %s links: %d", inode.permissao, inode.usuario, inode.grupo,
				inode.tamanho, inode.data, inode.hora, inode.links);
		printf("\n    ponteiros:");
		for(p=0; p<TF_PONTEIROS; p++){
			if(inode.ponteiro[p] != -1)
				printf(" %d", inode.ponteiro[p]);
		}
		printf("\n");
	}
}

void relEstruturas(int dir){
	struct TpEntrada entrada;
	char caminho[TF_CAMINHO+TF_NOME+1];
	int i, qtde;
	
	caminhoDiretorio(dir, caminho);
	cor(34);
	printf("%s\n", caminho);
	cor(0);
	mostrarInodes(dir);
	qtde = qtdeEntradas(dir);
	printf("  [Arquivo de diretorio]\n");
	for(i=0; i<qtde; i++){
		entrada = pegarEntrada(dir, i);
		printf("    %d\t%s\n", entrada.inode, entrada.nome);
	}
	
	for(i=2; i<qtde; i++){
		entrada = pegarEntrada(dir, i);
		if(tipoArquivo(entrada.inode) == 'd')
			relEstruturas(entrada.inode);
		else{
			caminhoEntrada(dir, entrada.nome, caminho);
			printf("%s\n", caminho);
			mostrarInodes(entrada.inode);
		}
	}
}

//8 - links simbolicos e fisicos, devolve quantos tem
int relLinks(int dir){
	struct TpEntrada entrada;
	char caminho[TF_CAMINHO+TF_NOME+1], destino[TF_CAMINHO];
	int i, qtde, cont;
	
	cont = 0;
	qtde = qtdeEntradas(dir);
	for(i=2; i<qtde; i++){
		entrada = pegarEntrada(dir, i);
		caminhoEntrada(dir, entrada.nome, caminho);
		switch(tipoArquivo(entrada.inode)){
			case 'd':
				cont += relLinks(entrada.inode);
				break;
			case 'l':
				lerLink(entrada.inode, destino);
				printf("simbolico  %s -> %s, inode %d", caminho, destino, entrada.inode);
				if(buscarCaminho(destino, 1) == -1)
					printf(" (quebrado)");
				printf("\n");
				cont++;
				break;
			default:
				if(disco.bloco[entrada.inode].inode.links > 1){
					printf("fisico     %s, inode %d com %d links\n", caminho, entrada.inode,
						disco.bloco[entrada.inode].inode.links);
					cont++;
				}
		}
	}
	return cont;
}

void relatorio(char opcao[], char caminho[]){
	switch(opcao[0]){
		case '1': relBlocos(caminho); break;
		case '2': relMaior(); break;
		case '3': relIntegridade(disco.raiz); break;
		case '4': relPerdidos(); break;
		case '5': relDisco(); break;
		case '6': relArvore(disco.raiz, 0); break;
		case '7': relEstruturas(disco.raiz); break;
		case '8':
			if(relLinks(disco.raiz) == 0)
				printf("Nenhum link criado\n");
			break;
		default:
			printf("rel 1 nome   blocos ocupados por um arquivo\n");
			printf("rel 2        maior arquivo que ainda pode ser criado\n");
			printf("rel 3        arquivos integros e corrompidos\n");
			printf("rel 4        blocos perdidos\n");
			printf("rel 5        todos os blocos do disco\n");
			printf("rel 6        arvore com os blocos de cada arquivo\n");
			printf("rel 7        inodes e arquivos de diretorio\n");
			printf("rel 8        links simbolicos e fisicos\n");
	}
}
