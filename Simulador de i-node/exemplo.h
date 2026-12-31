// DISCO DE EXEMPLO COM 80 BLOCOS JA OCUPADOS

void exemploDado(int num){
	reservarBloco(num);
	iniciarDado(num);
}

//blocos[] termina com -1, o indireto so e usado se passar de 5 blocos
int exemploArquivo(char nome[], int dir, char permissao[], int inode, int blocos[], int indireto){
	int i;
	
	reservarBloco(inode);
	iniciarInode(inode, 0, permissao, 0);
	for(i=0; blocos[i]!=-1; i++){
		exemploDado(blocos[i]);
		if(i == 5){
			reservarBloco(indireto);
			iniciarInode(indireto, 1, "----------", 0);
			disco.bloco[inode].inode.ponteiro[5] = indireto;
		}
		ligarBloco(inode, i, blocos[i]);
	}
	disco.bloco[inode].inode.tamanho = i*TAM_BLOCO;
	
	if(permissao[0] == 'd'){
		inserirEntrada(inode, ".", inode);
		inserirEntrada(inode, "..", dir);
	}
	if(inode != dir)
		inserirEntrada(dir, nome, inode);
	return inode;
}

void carregarExemplo(){
	int raiz[] = {2, -1}, readme[] = {7, 12, 23, 26, 1, 58, -1}, icone[] = {63, 51, 46, -1};
	int programa[] = {19, -1}, retrato[] = {36, 20, 33, -1}, relat[] = {17, 28, 11, 53, 59, 72, 10, 13, -1};
	int format[] = {37, -1}, carta[] = {60, 44, -1}, programac[] = {27, 55, -1};
	int boot[] = {70, -1}, bin[] = {39, -1}, kernel[] = {24, 32, -1};
	int perdidos[] = {8, 9, 15, 21, 38, 40, 41, 43, 48, 76, -1}, ruins[] = {33, 37, 44, 55, -1};
	int i;
	
	//a raiz tem 12 entradas, por isso ela pega mais um bloco livre quando passa de 10
	disco.raiz = exemploArquivo("/", 0, "drwxr-xr-x", 0, raiz, -1);
	disco.atual = disco.raiz;
	exemploArquivo("Readme.txt", 0, "-rw-r--r--", 16, readme, 45);
	exemploArquivo("Icone.gif", 0, "-rw-r--r--", 14, icone, -1);
	exemploArquivo("programa", 0, "-rwxr-xr-x", 3, programa, -1);
	exemploArquivo("Retrato.jpg", 0, "-rw-r--r--", 29, retrato, -1);
	exemploArquivo("Relat.pdf", 0, "-rw-r--r--", 6, relat, 18);
	exemploArquivo("Format.exe", 0, "-rwxr-xr-x", 31, format, -1);
	exemploArquivo("Carta.doc", 0, "-rw-r--r--", 67, carta, -1);
	exemploArquivo("Programa.c", 0, "-rw-r--r--", 73, programac, -1);
	for(i=0; perdidos[i]!=-1; i++){
		exemploDado(perdidos[i]);
	}
	exemploArquivo("kernel", exemploArquivo("Boot", 0, "drwxr-xr-x", 4, boot, -1), "-rwxr-xr-x", 35, kernel, -1);
	exemploArquivo("bin", 0, "drwxr-xr-x", 62, bin, -1);
	for(i=0; ruins[i]!=-1; i++){
		disco.bloco[ruins[i]].tipo = 'B';
	}
}
