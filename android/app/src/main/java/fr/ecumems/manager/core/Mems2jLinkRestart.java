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
    static final class SwitchSeries{
        int count,min,max;long first=-1,last=-1;boolean gap;
        void add(int v,long elapsed,int duration){
            if(v<0||v>1||elapsed<0||elapsed>duration)return;
            if(last>=0&&(elapsed<last||elapsed-last>3000)){gap=true;return;}
            if(count++==0){first=elapsed;min=max=v;}else{min=Math.min(min,v);max=Math.max(max,v);}
            last=elapsed;
        }
        boolean complete(int duration){return !gap&&count>=2&&first>=0&&first<=duration/2&&last>=duration/2&&last<=duration;}
        String verdict(int expected,int duration){
            if(!complete(duration))return "non qualifiée";
            return min==max?(min==expected?"conforme":"état inattendu"):"intermittente";
        }
        String report(int expected,int duration){return verdict(expected,duration)+" · n="+count+(count>0?" min="+min+" max="+max:"");}
    }
    static boolean stopped(Transport tx,BooleanSupplier stop)throws IOException{
        if(stop.getAsBoolean())return false;
        byte[] state=tx.read(Hex.bytes(0x21,0x14),Hex.bytes(0x61,0x14),400);
        if(stop.getAsBoolean())return false;
        byte[] rpm=tx.read(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),400);
        return state!=null&&state.length>=3&&KwpCodec.prefix(state,Hex.bytes(0x61,0x14))&&(Hex.u(state[2])&0x18)==0&&Mems2jWorkshop.engineStopped(rpm);
    }
    static SwitchSeries collect(Transport tx,BooleanSupplier stop,LongSupplier clock,int duration)throws IOException{
        SwitchSeries s=new SwitchSeries();long start=clock.getAsLong();
        while(!stop.getAsBoolean()&&clock.getAsLong()-start<duration){
            byte[] p=tx.read(Hex.bytes(0x21,0x0f),Hex.bytes(0x61,0x0f),400);
            long now=clock.getAsLong()-start;
            if(p!=null&&p.length>=3&&KwpCodec.prefix(p,Hex.bytes(0x61,0x0f)))s.add((Hex.u(p[2])&2)!=0?1:0,now,duration);
            if(now<duration)tx.pause((int)Math.min(40,duration-now));
        }
        return s;
    }
    static void ignition(Mems2jWorkshop.Result r,Transport tx,BooleanSupplier stop,LongSupplier clock,Consumer<String> progress){
        Gate gate=r.request.restartGate;boolean contactPrompted=false,reopened=false;long offWait=0;
        SwitchSeries before=new SwitchSeries(),after=new SwitchSeries();
        boolean timed=r.request.action==Mems2jWorkshop.Action.IGNITION_CYCLE;
        try{
            if(!stopped(tx,stop)){r.detail="Arrêt moteur non confirmé ; liaison inchangée";return;}
            if(stop.getAsBoolean())return;
            gate.open(1);contactPrompted=true;progress.accept("Couper le contact, moteur arrêté, et confirmer immédiatement (dans les 5 s). Ne pas débrancher le câble.");
            if(!await(gate,1,tx,stop,clock)){r.detail="Confirmation contact OFF absente";return;}
            gate.clear();progress.accept("Lecture du contact OFF en cours (fenêtre 1 s)");
            // Loss of communication on key-off is not a valid zero flag.
            // Still restore the transport in a fresh session if the operator
            // confirms; the absent first phase stays unqualified.
            try{before=collect(tx,stop,clock,1000);}catch(IOException e){r.detail="Lecture OFF interrompue ; ";}
            if(stop.getAsBoolean())return;
            tx.suspend();
            long closedAt=clock.getAsLong();
            if(timed){
                while(!stop.getAsBoolean()&&clock.getAsLong()-closedAt<10000){
                    long elapsed=clock.getAsLong()-closedAt;
                    progress.accept("Liaison fermée · garder le contact coupé · attente "+((10000-elapsed+999)/1000)+" s");
                    tx.pause((int)Math.min(1000,Math.max(1,10000-elapsed)));
                }
                offWait=clock.getAsLong()-closedAt;
            }
            if(stop.getAsBoolean())return;
            gate.open(2);progress.accept("Port USB fermé · remettre le contact II sans démarrer puis confirmer.");
            if(!await(gate,2,tx,stop,clock)){r.detail+="Remise du contact non confirmée";return;}
            gate.clear();progress.accept("Réouverture USB et nouveau réveil ECU en cours");
            tx.resume(stop);reopened=!stop.getAsBoolean();
            if(!reopened)return;
            if(stopped(tx,stop))after=collect(tx,stop,clock,3000);
            else {r.detail+="Moteur arrêté non confirmé après réouverture ; ";return;}
            boolean complete=!stop.getAsBoolean()&&before.complete(1000)&&after.complete(3000)&&(!timed||offWait>=10000);
            boolean passed=complete&&"conforme".equals(before.verdict(0,1000))&&"conforme".equals(after.verdict(1,3000));
            r.detail+=!complete?"Cycle non concluant":passed?"Deux états électriques demandés reçus correctement":"État incorrect ou intermittent : contrôler commutateur, câblage et entrée ECM";
        }catch(IOException|RuntimeException e){r.detail+="Échange interrompu : "+e.getMessage();r.failed=true;}
        finally{
            gate.clear();r.interrupted=stop.getAsBoolean();if(contactPrompted&&!reopened)r.failed=true;
            r.detail+=(r.detail.isEmpty()?"":" · ")+"OFF "+before.report(0,1000)+" · ON "+after.report(1,3000)+(timed?" · attente liaison fermée "+offWait+" ms":"")+
                " · Nouvelle session "+(reopened?"confirmée":"non confirmée")+" · Aucune commande précédente rejouée.";
        }
    }
    static void run(Mems2jWorkshop.Result r,Transport tx,BooleanSupplier stop,LongSupplier clock,Consumer<String> progress){
        if(r.request.action!=Mems2jWorkshop.Action.LINK_RESTART){ignition(r,tx,stop,clock,progress);return;}
        Gate gate=r.request.restartGate;boolean closing=false,reopened=false;
        try{
            if(stop.getAsBoolean())return;
            if(!stopped(tx,stop)){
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
