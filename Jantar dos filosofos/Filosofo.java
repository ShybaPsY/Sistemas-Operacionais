public class Filosofo extends Thread
{
    private Mesa mesa;
    private int pos, rodadas;

    public Filosofo(Mesa mesa, int pos, int rodadas)
    {
        this.mesa = mesa;
        this.pos = pos;
        this.rodadas = rodadas;
    }

    public void run()
    {
        try
        {
            for(int i = 0; i < rodadas; i++)
            {
                sleep((int)(Math.random() * 100)); //pensando
                mesa.pegarGarfos(pos);
                sleep((int)(Math.random() * 100)); //comendo
                mesa.devolverGarfos(pos);
            }
        }
        catch(InterruptedException e)
        {
            System.out.println("Filosofo " + pos + " foi interrompido");
        }
    }
}
