// COMANDOS DO PROMPT

char ehNumero(char texto[]){
	int i;
	
	for(i=0; texto[i]!='\0'; i++){
		if(!isdigit((unsigned char)texto[i]))
			return 0;
	}
	return i>0 && i<9;
}

//confere tudo que precisa para colocar uma entrada nova no diretorio
//custo = blocos que o arquivo novo vai gastar
char podeCriar(char comando[], struct TpAlvo alvo, int custo){
	char caminho[TF_CAMINHO+TF_NOME+1];
	
	if(alvo.dir == -1)
		erro(comando, "caminho invalido");
	else{
		if(alvo.inode != -1)
			erro(comando, "ja existe um arquivo ou diretorio com esse nome");
		else{
			if(!temPermissao(alvo.dir, 'w'))
				erro(comando, "sem permissao de escrita no diretorio");
			else{
				caminhoEntrada(alvo.dir, alvo.nome, caminho);
				if(strlen(caminho) >= TF_CAMINHO)
					erro(comando, "o caminho ficou muito grande");
				else{
					if(custo+custoEntrada(alvo.dir) > disco.livres.topo)
						erro(comando, "nao tem espaco no disco");
					else
						return 1;
				}
			}
		}
	}
	return 0;
}

//confere tudo que precisa para tirar a entrada do diretorio
char podeExcluir(char comando[], struct TpAlvo alvo){
	if(alvo.dir==-1 || alvo.inode==-1)
		erro(comando, "nao encontrado");
	else{
		if(!temPermissao(alvo.dir, 'w'))
			erro(comando, "sem permissao de escrita no diretorio");
		else
			return 1;
	}
	return 0;
}

void mostrarNome(struct TpEntrada entrada){
	switch(tipoArquivo(entrada.inode)){
		case 'd': cor(34); break;
		case 'l': cor(36); break;
	}
	printf("%s", entrada.nome);
	cor(0);
}

void ls(char detalhes, char caminho[]){
	struct TpEntrada entrada;
	struct TpInode inode;
	char destino[TF_CAMINHO];
	int dir, i, qtde;
	
	dir = disco.atual;
	if(caminho[0] != '\0')
		dir = buscarCaminho(caminho, 1);
	if(dir==-1 || tipoArquivo(dir)!='d')
		erro("ls", "diretorio nao encontrado");
	else{
		if(!temPermissao(dir, 'r'))
			erro("ls", "sem permissao de leitura");
		else{
			if(corrompido(dir))
				erro("ls", "o diretorio esta corrompido");
			else{
				qtde = qtdeEntradas(dir);
				for(i=0; i<qtde; i++){
					entrada = pegarEntrada(dir, i);
					if(detalhes){
						inode = disco.bloco[entrada.inode].inode;
						printf("%s %d %s %s %d %s %s %d ", inode.permissao, inode.links, inode.usuario,
							inode.grupo, inode.tamanho, inode.data, inode.hora, entrada.inode);
					}
					mostrarNome(entrada);
					if(detalhes && tipoArquivo(entrada.inode)=='l'){
						lerLink(entrada.inode, destino);
						printf(" -> %s", destino);
					}
					printf("\n");
				}
			}
		}
	}
}

void cd(char caminho[]){
	int dir;
	
	dir = buscarCaminho(caminho, 1);
	if(dir==-1 || tipoArquivo(dir)!='d')
		erro("cd", "diretorio nao encontrado");
	else{
		if(!temPermissao(dir, 'x'))
			erro("cd", "sem permissao de execucao");
		else{
			if(corrompido(dir))
				erro("cd", "o diretorio esta corrompido");
			else
				disco.atual = dir;
		}
	}
}

void mostrarBlocos(int inode){
	struct TpLista lista;
	int i;
	
	lista = blocosArquivo(inode);
	for(i=0; i<lista.tlInode; i++){
		printf(" %c%d", disco.bloco[lista.inode[i]].tipo, lista.inode[i]);
	}
	for(i=0; i<lista.tlDado; i++){
		printf(" %c%d", disco.bloco[lista.dado[i]].tipo, lista.dado[i]);
	}
	printf("\n");
}

void touch(char caminho[], char tamanho[]){
	struct TpAlvo alvo;
	int bytes, inode;
	
	if(!ehNumero(tamanho))
		erro("touch", "tamanho invalido");
	else{
		bytes = atoi(tamanho);
		alvo = localizar(caminho);
		if(podeCriar("touch", alvo, qtdeInodes(qtdeDados(bytes)) + qtdeDados(bytes))){
			inode = criarArquivo("-rw-r--r--", bytes);
			inserirEntrada(alvo.dir, alvo.nome, inode);
			printf("%s criado nos blocos:", alvo.nome);
			mostrarBlocos(inode);
		}
	}
}

//o diretorio ja nasce com dois arquivos
void criarPasta(char caminho[]){
	struct TpAlvo alvo;
	int dir, custo;
	
	alvo = localizar(caminho);
	custo = 2 + qtdeInodes(3)+3 + qtdeInodes(2)+2;
	if(podeCriar("mkdir", alvo, custo)){
		dir = criarDiretorio(alvo.dir);
		inserirEntrada(dir, "arquivo1.txt", criarArquivo("-rw-r--r--", 25));
		inserirEntrada(dir, "arquivo2.txt", criarArquivo("-rw-r--r--", 15));
		inserirEntrada(alvo.dir, alvo.nome, dir);
		printf("%s criado nos blocos:", alvo.nome);
		mostrarBlocos(dir);
	}
}

void removerPasta(char caminho[]){
	struct TpAlvo alvo;
	
	alvo = localizar(caminho);
	if(podeExcluir("rmdir", alvo)){
		if(tipoArquivo(alvo.inode) != 'd')
			erro("rmdir", "isso nao e um diretorio");
		else{
			if(alvo.inode==disco.raiz || alvo.inode==disco.atual || strcmp(alvo.nome, ".")==0 || strcmp(alvo.nome, "..")==0)
				erro("rmdir", "nao da para remover esse diretorio");
			else{
				if(qtdeEntradas(alvo.inode) > 2)
					erro("rmdir", "o diretorio nao esta vazio");
				else{
					excluirEntrada(alvo.dir, alvo.nome);
					apagarArquivo(alvo.inode);
				}
			}
		}
	}
}

//tira a entrada, o arquivo so e apagado quando nao sobra nenhum link fisico
void tirarLink(struct TpAlvo alvo){
	excluirEntrada(alvo.dir, alvo.nome);
	disco.bloco[alvo.inode].inode.links--;
	if(disco.bloco[alvo.inode].inode.links == 0)
		apagarArquivo(alvo.inode);
	else
		printf("O inode %d continua com %d link(s)\n", alvo.inode, disco.bloco[alvo.inode].inode.links);
}

void rm(char caminho[]){
	struct TpAlvo alvo;
	
	alvo = localizar(caminho);
	if(podeExcluir("rm", alvo)){
		if(tipoArquivo(alvo.inode) == 'd')
			erro("rm", "isso e um diretorio, use o rmdir");
		else
			tirarLink(alvo);
	}
}

void vi(char caminho[]){
	int inode;
	
	inode = buscarCaminho(caminho, 1);
	if(inode == -1)
		erro("vi", "arquivo nao encontrado");
	else{
		if(tipoArquivo(inode) == 'd')
			erro("vi", "isso e um diretorio");
		else{
			if(!temPermissao(inode, 'r'))
				erro("vi", "sem permissao de leitura");
			else{
				if(corrompido(inode))
					erro("vi", "o arquivo esta corrompido");
				else
					printf("O arquivo %s foi visualizado\n", caminho);
			}
		}
	}
}

//ex: chmod +go rw arquivo
void mudarPermissao(char quem[], char bits[], char caminho[]){
	char ordem[] = "ugo", letras[] = "rwx", valido;
	int inode, i, j;
	
	valido = (quem[0]=='+' || quem[0]=='-') && quem[1]!='\0' && bits[0]!='\0';
	for(i=1; quem[i]!='\0'; i++){
		quem[i] = tolower(quem[i]);
		if(strchr(ordem, quem[i]) == NULL)
			valido = 0;
	}
	for(i=0; bits[i]!='\0'; i++){
		bits[i] = tolower(bits[i]);
		if(strchr(letras, bits[i]) == NULL)
			valido = 0;
	}
	
	if(!valido)
		erro("chmod", "use chmod +ugo rwx nome ou chmod -ugo rwx nome");
	else{
		inode = buscarCaminho(caminho, 1);
		if(inode == -1)
			erro("chmod", "nao encontrado");
		else{
			for(i=0; i<3; i++){
				for(j=0; j<3; j++){
					if(strchr(quem, ordem[i])!=NULL && strchr(bits, letras[j])!=NULL){
						if(quem[0] == '+')
							disco.bloco[inode].inode.permissao[1+i*3+j] = letras[j];
						else
							disco.bloco[inode].inode.permissao[1+i*3+j] = '-';
					}
				}
			}
			printf("%s %s\n", disco.bloco[inode].inode.permissao, caminho);
		}
	}
}

//a entrada nova aponta para o mesmo inode
void linkFisico(char origem[], char destino[]){
	struct TpAlvo alvo;
	int inode;
	
	inode = buscarCaminho(origem, 1);
	if(inode == -1)
		erro("link", "origem nao encontrada");
	else{
		if(tipoArquivo(inode) == 'd')
			erro("link", "nao pode ter link fisico de diretorio");
		else{
			if(!temPermissao(inode, 'r'))
				erro("link", "sem permissao de leitura na origem");
			else{
				alvo = localizar(destino);
				if(podeCriar("link", alvo, 0)){
					inserirEntrada(alvo.dir, alvo.nome, inode);
					disco.bloco[inode].inode.links++;
					printf("%s aponta para o inode %d, que agora tem %d links\n", alvo.nome, inode,
						disco.bloco[inode].inode.links);
				}
			}
		}
	}
}

//arquivo novo que guarda o caminho da origem
void linkSimbolico(char origem[], char destino[]){
	struct TpAlvo alvo, orig;
	char caminho[TF_CAMINHO+TF_NOME+1];
	int inode;
	
	orig = localizar(origem);
	if(orig.inode == -1)
		erro("link", "origem nao encontrada");
	else{
		if(!temPermissao(orig.inode, 'r'))
			erro("link", "sem permissao de leitura na origem");
		else{
			if(tipoArquivo(orig.inode) == 'd')
				caminhoDiretorio(orig.inode, caminho);
			else
				caminhoEntrada(orig.dir, orig.nome, caminho);
			alvo = localizar(destino);
			if(podeCriar("link", alvo, qtdeInodes(qtdeDados(strlen(caminho))) + qtdeDados(strlen(caminho)))){
				inode = criarArquivo("lrwxrwxrwx", strlen(caminho));
				gravarLink(inode, caminho);
				inserirEntrada(alvo.dir, alvo.nome, inode);
				printf("%s -> %s\n", alvo.nome, caminho);
			}
		}
	}
}

void removerLink(char opcao[], char caminho[]){
	struct TpAlvo alvo;
	
	alvo = localizar(caminho);
	if(podeExcluir("unlink", alvo)){
		if(strcmp(opcao, "-s") == 0){
			if(tipoArquivo(alvo.inode) != 'l')
				erro("unlink", "isso nao e um link simbolico");
			else
				tirarLink(alvo);
		}
		else{
			if(tipoArquivo(alvo.inode)=='d' || disco.bloco[alvo.inode].inode.links==1)
				erro("unlink", "esse arquivo nao tem outro link fisico");
			else
				tirarLink(alvo);
		}
	}
}

void bad(char numero[]){
	int num;
	
	if(!ehNumero(numero) || atoi(numero)>=disco.tl)
		erro("bad", "esse bloco nao existe");
	else{
		num = atoi(numero);
		if(disco.bloco[num].tipo == 'F')
			reservarBloco(num);
		disco.bloco[num].tipo = 'B';
		printf("Bloco %d marcado como defeituoso\n", num);
	}
}

void df(){
	int i, ruins, livres;
	
	ruins = 0;
	for(i=0; i<disco.tl; i++){
		if(disco.bloco[i].tipo == 'B')
			ruins++;
	}
	livres = disco.livres.topo;
	printf("\t\tblocos\tbytes\n");
	printf("Total\t\t%d\t%d\n", disco.tl, disco.tl*TAM_BLOCO);
	printf("Ocupado\t\t%d\t%d\n", disco.tl-livres-ruins, (disco.tl-livres-ruins)*TAM_BLOCO);
	printf("Livre\t\t%d\t%d\n", livres, livres*TAM_BLOCO);
	printf("Defeituoso\t%d\t%d\n", ruins, ruins*TAM_BLOCO);
}
