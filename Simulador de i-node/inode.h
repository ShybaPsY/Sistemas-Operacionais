// INODES E BLOCOS DOS ARQUIVOS

struct TpLista{
	int tlInode, tlDado;
	int inode[MAX_BLOCOS];	//o primeiro e o principal
	int dado[MAX_BLOCOS];
};

void iniciarInode(int num, int nivel, char permissao[], int tamanho){
	time_t agora;
	int i;
	
	disco.bloco[num].tipo = 'I';
	disco.bloco[num].conteudo = 'I';
	disco.bloco[num].inode.nivel = nivel;
	strcpy(disco.bloco[num].inode.permissao, permissao);
	disco.bloco[num].inode.tamanho = tamanho;
	strcpy(disco.bloco[num].inode.usuario, USUARIO);
	strcpy(disco.bloco[num].inode.grupo, GRUPO);
	disco.bloco[num].inode.links = 1;
	agora = time(NULL);
	strftime(disco.bloco[num].inode.data, 11, "%d/%m/%Y", localtime(&agora));
	strftime(disco.bloco[num].inode.hora, 6, "%H:%M", localtime(&agora));
	for(i=0; i<TF_PONTEIROS; i++){
		disco.bloco[num].inode.ponteiro[i] = -1;
	}
}

int criarInode(int nivel, char permissao[], int tamanho){
	int num;
	
	num = blocoLivre();
	iniciarInode(num, nivel, permissao, tamanho);
	return num;
}

void iniciarDado(int num){
	disco.bloco[num].tipo = 'A';
	disco.bloco[num].conteudo = 'A';
	disco.bloco[num].tl = 0;
	disco.bloco[num].texto[0] = '\0';
}

//todos os blocos do arquivo, os inodes de extensao que aparecem vao para o fim da lista
//e sao olhados depois, assim os dados ja saem na ordem do arquivo
struct TpLista blocosArquivo(int inode){
	struct TpLista lista;
	int i, p, num;
	
	lista.tlInode = 1;
	lista.tlDado = 0;
	lista.inode[0] = inode;
	for(i=0; i<lista.tlInode; i++){
		for(p=0; p<TF_PONTEIROS; p++){
			num = disco.bloco[lista.inode[i]].inode.ponteiro[p];
			if(num != -1){
				if(disco.bloco[num].conteudo == 'I'){
					lista.inode[lista.tlInode] = num;
					lista.tlInode++;
				}
				else{
					lista.dado[lista.tlDado] = num;
					lista.tlDado++;
				}
			}
		}
	}
	return lista;
}

//quantos inodes precisa para guardar essa quantidade de blocos de dados
int qtdeInodes(int dados){
	int total = 1;
	
	//os inodes principais de um arquivo muito grande ficam encadeados
	//o ultimo ponteiro do indireto triplo aponta para o proximo, por isso cabe 1 a menos
	while(dados > MAX_DIRETO){
		total += 39;
		dados -= MAX_DIRETO-1;
	}
	
	dados -= 5;
	if(dados > 0)
		total++;
	dados -= 5;
	if(dados > 0){
		if(dados > 25)
			total += 6;
		else
			total += 1 + (dados+4)/5;
	}
	dados -= 25;
	if(dados > 0)
		total += 1 + (dados+24)/25 + (dados+4)/5;
	return total;
}

int qtdeDados(int bytes){
	return (bytes+TAM_BLOCO-1) / TAM_BLOCO;
}

//coloca o bloco na posicao pos do arquivo, cria os inodes de extensao que faltarem
void ligarBloco(int inode, int pos, int dado){
	int nivel, cabe, p, novo;
	
	if(pos < 5)
		disco.bloco[inode].inode.ponteiro[pos] = dado;
	else{
		if(pos < MAX_DIRETO){
			pos -= 5;
			nivel = 1;
			cabe = 5;
			while(pos >= cabe){
				pos -= cabe;
				cabe *= 5;
				nivel++;
			}
			p = 4+nivel;
			while(cabe > 1){
				if(disco.bloco[inode].inode.ponteiro[p] == -1)
					disco.bloco[inode].inode.ponteiro[p] = criarInode(nivel, "----------", 0);
				inode = disco.bloco[inode].inode.ponteiro[p];
				cabe /= 5;
				p = pos/cabe;
				pos = pos%cabe;
			}
			disco.bloco[inode].inode.ponteiro[p] = dado;
		}
		else{
			//ultimo ponteiro do indireto triplo
			inode = disco.bloco[inode].inode.ponteiro[7];
			inode = disco.bloco[inode].inode.ponteiro[4];
			inode = disco.bloco[inode].inode.ponteiro[4];
			novo = disco.bloco[inode].inode.ponteiro[4];
			if(disco.bloco[novo].conteudo == 'A'){
				//troca o dado que estava nele pelo proximo inode principal
				p = novo;
				novo = criarInode(0, "----------", 0);
				disco.bloco[novo].inode.ponteiro[0] = p;
				disco.bloco[inode].inode.ponteiro[4] = novo;
			}
			ligarBloco(novo, pos-(MAX_DIRETO-1), dado);
		}
	}
}

//tira o bloco do arquivo e tambem os inodes de extensao que ficarem vazios
void desligarBloco(int inode, int num){
	struct TpLista lista;
	int i, p, usados;
	
	lista = blocosArquivo(inode);
	liberarBloco(num);
	for(i=lista.tlInode-1; i>=0; i--){
		usados = 0;
		for(p=0; p<TF_PONTEIROS; p++){
			if(disco.bloco[lista.inode[i]].inode.ponteiro[p] == num)
				disco.bloco[lista.inode[i]].inode.ponteiro[p] = -1;
			if(disco.bloco[lista.inode[i]].inode.ponteiro[p] != -1)
				usados++;
		}
		if(usados==0 && i>0){
			num = lista.inode[i];
			liberarBloco(num);
		}
	}
}

//cria o arquivo com todos os blocos, quem chama confere se tem espaco
int criarArquivo(char permissao[], int bytes){
	int inode, i, qtde, dado;
	
	inode = criarInode(0, permissao, bytes);
	qtde = qtdeDados(bytes);
	for(i=0; i<qtde; i++){
		dado = blocoLivre();
		iniciarDado(dado);
		ligarBloco(inode, i, dado);
	}
	return inode;
}

void apagarArquivo(int inode){
	struct TpLista lista;
	int i;
	
	lista = blocosArquivo(inode);
	for(i=0; i<lista.tlDado; i++){
		liberarBloco(lista.dado[i]);
	}
	for(i=0; i<lista.tlInode; i++){
		liberarBloco(lista.inode[i]);
	}
}

char corrompido(int inode){
	struct TpLista lista;
	int i;
	
	lista = blocosArquivo(inode);
	for(i=0; i<lista.tlInode; i++){
		if(disco.bloco[lista.inode[i]].tipo == 'B')
			return 1;
	}
	for(i=0; i<lista.tlDado; i++){
		if(disco.bloco[lista.dado[i]].tipo == 'B')
			return 1;
	}
	return 0;
}

//d = diretorio, l = link simbolico, - = arquivo
char tipoArquivo(int inode){
	return disco.bloco[inode].inode.permissao[0];
}

//so existe um usuario e ele e o dono de tudo, entao so olha as permissoes do u
char temPermissao(int inode, char letra){
	int i;
	
	for(i=1; i<=3; i++){
		if(disco.bloco[inode].inode.permissao[i] == letra)
			return 1;
	}
	return 0;
}
