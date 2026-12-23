package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;

/** One historical FA request; no inference of physical reboot. */
public final class RoscoRestart {
    private RoscoRestart(){}
    interface Transport {
        RoscoWorkshop.Safety read()throws IOException;
        int restart(long deadline)throws IOException;
    }
    public static final class Result {
        public boolean attempted,interrupted,communicationLost;
        public int reply=-1;
        public String detail="";
        public boolean acknowledged(){return attempted&&reply==0;}
        public boolean uncertain(){return communicationLost||(attempted&&reply!=0);}
        public String description(){
            return "Réinitialiser le calculateur (FA) : "+(!attempted?"commande non envoyée":acknowledged()?"acquittement 00 reçu, redémarrage physique non vérifié":reply<0?"réponse absente, résultat indéterminé":"réponse "+String.format(java.util.Locale.ROOT,"%02X",reply)+", réinitialisation non confirmée")+
                (interrupted?" · Interrompu":"")+(detail.isEmpty()?"":" · "+detail)+(attempted?" · Session fermée, reconnexion manuelle uniquement.":"");
        }
    }
    static Result run(Transport transport,BooleanSupplier stopped,LongSupplier clock){
        Result r=new Result();
        try{
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            RoscoWorkshop.Safety safe=transport.read();
            if(safe==null||!safe.stationary||stopped.getAsBoolean()){
                r.interrupted=true;r.detail="Moteur arrêté et mesure récente requis";return r;
            }
            long deadline=clock.getAsLong()+700;
            r.attempted=true;r.reply=transport.restart(deadline);
        }catch(IOException|RuntimeException e){r.communicationLost=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stopped.getAsBoolean();}
        return r;
    }
}
