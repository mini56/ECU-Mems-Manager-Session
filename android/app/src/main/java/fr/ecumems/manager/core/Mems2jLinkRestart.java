package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.LongSupplier;
/** DDBR3904/2905: close and reopen the same local diagnostic transport.
 * No 20, reset ECU or replay of earlier workshop commands. */
public final class Mems2jLinkRestart {
    private Mems2jLinkRestart(){}
    public static final class Gate{
        private final AtomicInteger phase=new AtomicInteger();
        void open(int number){phase.set(number);}
        void clear(){phase.set(0);}
        public boolean pending(){return phase.get()>0;}
        public int stage(){return Math.abs(phase.get());}
        public boolean confirm(){int n=phase.get();return n>0&&phase.compareAndSet(n,-n);}
        boolean confirmed(int number){return phase.get()==-number;}
    }
    interface Transport{
        byte[] read(byte[] command,byte[] expected,int timeout)throws IOException;
        void suspend()throws IOException;
        void resume(BooleanSupplier stop)throws IOException;
        void pause(int millis)throws IOException;
    }
    static boolean await(Gate gate,int stage,Transport tx,BooleanSupplier stop,LongSupplier clock)throws IOException{
        long until=clock.getAsLong()+30000;
        while(!stop.getAsBoolean()&&!gate.confirmed(stage)&&clock.getAsLong()<until)tx.pause(25);
        return !stop.getAsBoolean()&&gate.confirmed(stage)&&clock.getAsLong()<=until;
    }
    static void run(Mems2jWorkshop.Result r,Transport tx,BooleanSupplier stop,LongSupplier clock,Consumer<String> progress){
        Gate gate=r.request.restartGate;boolean closing=false,reopened=false;
        try{
            if(stop.getAsBoolean())return;
            byte[] state=tx.read(Hex.bytes(0x21,0x14),Hex.bytes(0x61,0x14),400);
            byte[] rpm=tx.read(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),400);
            if(state==null||state.length<3||!KwpCodec.prefix(state,Hex.bytes(0x61,0x14))||(Hex.u(state[2])&0x18)!=0||!Mems2jWorkshop.engineStopped(rpm)){
                r.detail="Arrêt moteur non confirmé ; liaison inchangée";return;
            }
            if(stop.getAsBoolean())return;
            closing=true;tx.suspend();
            gate.open(2);progress.accept("Port USB série fermé · laisser le contact en II, moteur arrêté · confirmer la réinitialisation.");
            if(!await(gate,2,tx,stop,clock)){r.detail="Réouverture non confirmée";return;}
            gate.clear();progress.accept("Réouverture USB et nouveau réveil ECU en cours");
            tx.resume(stop);reopened=!stop.getAsBoolean();
            r.detail=reopened?"Port USB rouvert et nouvelle session ECU confirmée ; aucune commande précédente relancée":"Réinitialisation interrompue";
        }catch(IOException|RuntimeException e){r.detail="Réinitialisation non confirmée : "+e.getMessage();r.failed=true;}
        finally{
            gate.clear();r.interrupted=stop.getAsBoolean();
            if(closing&&!reopened)r.failed=true;
            if(r.detail.isEmpty())r.detail="Réinitialisation non effectuée";
        }
    }
}
