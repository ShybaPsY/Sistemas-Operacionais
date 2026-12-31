//o monitor: so uma thread por vez executa os metodos synchronized
public class Mesa
{
    private String[] estado;
    private int[] refeicoes;
    private int tl;

    public Mesa(int tl)
    {
        this.tl = tl;
        estado = new String[tl];
        refeicoes = new int[tl];
        for(int i = 0; i < tl; i++)
            estado[i] = "PENSANDO";
    }

    private int esquerda(int i)
    {
        return (i + tl - 1) % tl;
    }

    private int direita(int i)
    {
        return (i + 1) % tl;
    }

    //pega os dois garfos juntos ou nenhum, por isso nao tem deadlock
    public synchronized void pegarGarfos(int i) throws InterruptedException
    {
        estado[i] = "FOME";
        exibir();
        while(estado[esquerda(i)].equals("COMENDO") || estado[direita(i)].equals("COMENDO"))
            wait();
        estado[i] = "COMENDO";
        refeicoes[i]++;
        exibir();
    }

    public synchronized void devolverGarfos(int i)
    {
        estado[i] = "PENSANDO";
        exibir();
        notifyAll();
    }

    private void exibir()
    {
        for(int i = 0; i < tl; i++)
            System.out.printf("%d:%-9s", i, estado[i]);
        System.out.println();
    }

    public void exibirRefeicoes()
    {
        System.out.println("\nRefeicoes de cada filosofo:");
        for(int i = 0; i < tl; i++)
            System.out.println("Filosofo " + i + ": " + refeicoes[i]);
    }
}
