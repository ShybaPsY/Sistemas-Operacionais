// DIRETORIOS
//as entradas ficam nos blocos de dados do diretorio, 10 em cada um
//as duas primeiras sao sempre o . e o ..

struct TpAlvo{
	int dir;	//inode do diretorio onde esta, -1 se o caminho nao existe
	char nome[TF_NOME];
	int inode;	//-1 se nao tem ninguem com esse nome
};

int qtdeEntradas(int dir){
	struct TpLista lista;
	int i, qtde = 0;
	
	lista = blocosArquivo(dir);
	for(i=0; i<lista.tlDado; i++){
		qtde += disco.bloco[lista.dado[i]].tl;
	}
	return qtde;
}

struct TpEntrada pegarEntrada(int dir, int pos){
	struct TpLista lista;
	
	lista = blocosArquivo(dir);
	return disco.bloco[lista.dado[pos/TF_ENTRADAS]].entrada[pos%TF_ENTRADAS];
}

//devolve a posicao ou -1
int buscarEntrada(int dir, char nome[]){
	struct TpLista lista;
	int i, j;
	
	lista = blocosArquivo(dir);
	for(i=0; i<lista.tlDado; i++){
		for(j=0; j<disco.bloco[lista.dado[i]].tl; j++){
			if(strcmp(disco.bloco[lista.dado[i]].entrada[j].nome, nome) == 0)
				return i*TF_ENTRADAS+j;
		}
	}
	return -1;
}

//blocos a mais que o diretorio vai gastar para receber uma entrada
int custoEntrada(int dir){
	struct TpLista lista;
	
	lista = blocosArquivo(dir);
	if(disco.bloco[lista.dado[lista.tlDado-1]].tl < TF_ENTRADAS)
		return 0;
	return 1 + qtdeInodes(lista.tlDado+1) - qtdeInodes(lista.tlDado);
}

void inserirEntrada(int dir, char nome[], int inode){
	struct TpLista lista;
	int num, tl;
	
	lista = blocosArquivo(dir);
	num = lista.dado[lista.tlDado-1];
	if(disco.bloco[num].tl == TF_ENTRADAS){
		num = blocoLivre();
		iniciarDado(num);
		ligarBloco(dir, lista.tlDado, num);
		disco.bloco[dir].inode.tamanho += TAM_BLOCO;
	}
	tl = disco.bloco[num].tl;
	strcpy(disco.bloco[num].entrada[tl].nome, nome);
	disco.bloco[num].entrada[tl].inode = inode;
	disco.bloco[num].tl++;
}

void excluirEntrada(int dir, char nome[]){
	struct TpLista lista;
	int pos, qtde, ultimo;
	
	lista = blocosArquivo(dir);
	pos = buscarEntrada(dir, nome);
	qtde = qtdeEntradas(dir);
	for( ; pos<qtde-1; pos++){
		disco.bloco[lista.dado[pos/TF_ENTRADAS]].entrada[pos%TF_ENTRADAS] =
			disco.bloco[lista.dado[(pos+1)/TF_ENTRADAS]].entrada[(pos+1)%TF_ENTRADAS];
	}
	
	ultimo = lista.dado[lista.tlDado-1];
	disco.bloco[ultimo].tl--;
	if(disco.bloco[ultimo].tl == 0){
		desligarBloco(dir, ultimo);
		disco.bloco[dir].inode.tamanho -= TAM_BLOCO;
	}
}

//cria so o diretorio com o . e o .., a raiz e o pai dela mesma
int criarDiretorio(int pai){
	int inode;
	
	inode = criarArquivo("drwxr-xr-x", TAM_BLOCO);
	if(pai == -1)
		pai = inode;
	inserirEntrada(inode, ".", inode);
	inserirEntrada(inode, "..", pai);
	return inode;
}

int paiDiretorio(int dir){
	return pegarEntrada(dir, 1).inode;
}

//sobe pelo .. ate a raiz e vai colocando os nomes na frente
void caminhoDiretorio(int dir, char caminho[]){
	struct TpEntrada entrada;
	char aux[TF_CAMINHO+TF_NOME+1];
	int pai, i;
	
	caminho[0] = '\0';
	while(dir != disco.raiz){
		pai = paiDiretorio(dir);
		i = 2;
		entrada = pegarEntrada(pai, i);
		while(entrada.inode != dir){
			i++;
			entrada = pegarEntrada(pai, i);
		}
		sprintf(aux, "/%s%s", entrada.nome, caminho);
		strcpy(caminho, aux);
		dir = pai;
	}
	if(caminho[0] == '\0')
		strcpy(caminho, "/");
}

void caminhoEntrada(int dir, char nome[], char caminho[]){
	caminhoDiretorio(dir, caminho);
	if(strcmp(caminho, "/") != 0)
		strcat(caminho, "/");
	strcat(caminho, nome);
}

//junta os pedacos do caminho guardados nos blocos do link simbolico
void lerLink(int inode, char caminho[]){
	struct TpLista lista;
	int i;
	
	lista = blocosArquivo(inode);
	caminho[0] = '\0';
	for(i=0; i<lista.tlDado; i++){
		strcat(caminho, disco.bloco[lista.dado[i]].texto);
	}
}

void gravarLink(int inode, char caminho[]){
	struct TpLista lista;
	int i;
	
	lista = blocosArquivo(inode);
	for(i=0; caminho[i]!='\0'; i++){
		disco.bloco[lista.dado[i/TAM_BLOCO]].texto[i%TAM_BLOCO] = caminho[i];
		disco.bloco[lista.dado[i/TAM_BLOCO]].texto[i%TAM_BLOCO+1] = '\0';
	}
}

// CAMINHOS

//anda pelo caminho e devolve o inode do fim, ou -1
//seguir = 1 se for para entrar no link simbolico que estiver no fim
int buscarCaminho(char caminho[], char seguir){
	char resto[2*TF_LINHA], aux[2*TF_LINHA], destino[TF_CAMINHO], nome[TF_LINHA];
	int dir, inode, i, j, pos, saltos;
	
	strcpy(resto, caminho);
	inode = disco.atual;
	if(resto[0] == '/')
		inode = disco.raiz;
	saltos = 0;
	i = 0;
	while(inode!=-1 && resto[i]!='\0'){
		while(resto[i] == '/'){
			i++;
		}
		j = 0;
		while(resto[i]!='/' && resto[i]!='\0'){
			nome[j] = resto[i];
			i++;
			j++;
		}
		nome[j] = '\0';
		
		if(j > 0){
			dir = inode;
			inode = -1;
			if(tipoArquivo(dir)=='d' && temPermissao(dir, 'x') && !corrompido(dir)){
				pos = buscarEntrada(dir, nome);
				if(pos != -1)
					inode = pegarEntrada(dir, pos).inode;
			}
			if(inode!=-1 && tipoArquivo(inode)=='l' && (seguir || resto[i]!='\0')){
				//troca o link pelo caminho dele e comeca de novo da raiz
				lerLink(inode, destino);
				saltos++;
				if(corrompido(inode) || saltos>10 || strlen(destino)+strlen(resto)-i>=2*TF_LINHA)
					inode = -1;
				else{
					sprintf(aux, "%s%s", destino, resto+i);
					strcpy(resto, aux);
					inode = disco.raiz;
					i = 0;
				}
			}
		}
	}
	return inode;
}

//separa o ultimo nome do caminho, serve para criar e excluir
struct TpAlvo localizar(char caminho[]){
	struct TpAlvo alvo;
	char dir[TF_LINHA];
	int i, pos;
	
	strcpy(dir, caminho);
	i = strlen(dir);
	while(i>1 && dir[i-1]=='/'){
		i--;
	}
	dir[i] = '\0';
	while(i>0 && dir[i-1]!='/'){
		i--;
	}
	
	alvo.dir = -1;
	alvo.inode = -1;
	alvo.nome[0] = '\0';
	if(strlen(dir+i) < TF_NOME){
		strcpy(alvo.nome, dir+i);
		dir[i] = '\0';
		alvo.dir = buscarCaminho(dir, 1);
		if(alvo.dir!=-1 && (tipoArquivo(alvo.dir)!='d' || !temPermissao(alvo.dir, 'x') || corrompido(alvo.dir)))
			alvo.dir = -1;
	}
	if(alvo.dir != -1){
		if(alvo.nome[0] == '\0') //o caminho era so a /
			alvo.inode = alvo.dir;
		else{
			pos = buscarEntrada(alvo.dir, alvo.nome);
			if(pos != -1)
				alvo.inode = pegarEntrada(alvo.dir, pos).inode;
		}
	}
	return alvo;
}
