public class Main
{
    public static void main(String[] args) throws InterruptedException
    {
        int tl = 5;
        Mesa mesa = new Mesa(tl);
        Filosofo[] filosofos = new Filosofo[tl];

        for(int i = 0; i < tl; i++)
        {
            filosofos[i] = new Filosofo(mesa, i, 5);
            filosofos[i].start();
        }
        for(int i = 0; i < tl; i++)
            filosofos[i].join();
        mesa.exibirRefeicoes();
    }
}
