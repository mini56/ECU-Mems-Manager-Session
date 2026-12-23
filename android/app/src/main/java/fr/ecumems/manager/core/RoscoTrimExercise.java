package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;

/** DAVP0002 reversible correction observation, not an EEPROM integrity test. */
public final class RoscoTrimExercise {
    private RoscoTrimExercise(){}
    public static final class Sample{
        public final boolean stationary;public final Integer raw;
        Sample(boolean stationary,Integer raw){this.stationary=stationary;this.raw=raw;}
        static Sample fromFrames(byte[] a,byte[] b,long elapsed){
            boolean stopped=RoscoWorkshop.Safety.from80(a,elapsed).stationary;
            Integer value=b!=null&&b.length>11&&Hex.u(b[0])==b.length?Hex.u(b[11]):null;
            return new Sample(stopped,value);
        }
        boolean usable(){return stationary&&raw!=null&&raw>=0&&raw<=255;}
    }
    interface Transport{
        Sample read(long deadline)throws IOException;
        int command(int cmd,long deadline)throws IOException;
    }
    public static final class Result{
        public Integer before,after,finalValue;
        public int command=-1,inverse=-1,reply=-1,inverseReply=-1;
        public boolean attempted,inverseAttempted,restored,lost,interrupted,unchanged;
        public String detail="";
        public boolean uncertain(){return lost||(attempted&&!restored&&!unchanged);}
        public String description(){
            return "Correction 7D/0B : "+show(before)+" → "+show(after)+" → "+show(finalValue)
                +" · "+(!attempted?"Commande non exécutée":restored?"Variation et retour à la valeur initiale relus":unchanged?"Variation non observée, valeur initiale relue ; aucun ordre inverse":"Restauration non confirmée")
                +(command<0?"":" · Commande "+Hex.of(Hex.bytes(command))+" réponse "+showReply(reply))
                +(inverseAttempted?" · Inverse "+Hex.of(Hex.bytes(inverse))+" réponse "+showReply(inverseReply):"")
                +(interrupted?" · Arrêt demandé ou conditions perdues":"")+(detail.isEmpty()?"":" · "+detail)
                +" · Comparaison brute uniquement ; aucun autotest EEPROM ni sauvegarde automatique."
                +(uncertain()?" · Vérifier la correction avant de démarrer ou de répéter ; diagnostic arrêté.":"");
        }
        private static String show(Integer n){return n==null?"--":n.toString();}
        private static String showReply(int n){return n<0?"--":Hex.of(Hex.bytes(n));}
    }
    static int direction(int raw){if(raw<0||raw>255)throw new IllegalArgumentException("correction");return raw==0?0x79:0x7a;}
    static int inverse(int command){if(command==0x79)return 0x7a;if(command==0x7a)return 0x79;throw new IllegalArgumentException("correction");}
    static Result run(Transport tx,BooleanSupplier stopped,BooleanSupplier available,LongSupplier clock){
        Result r=new Result();long deadline=clock.getAsLong()+6000;
        try{
            if(stopped.getAsBoolean()||!available.getAsBoolean()){r.interrupted=true;return r;}
            Sample initial=tx.read(deadline);r.before=initial==null?null:initial.raw;
            if(initial==null||!initial.usable()||stopped.getAsBoolean()||!available.getAsBoolean()||deadline-clock.getAsLong()<4400){
                r.interrupted=true;r.detail="Conditions moteur arrêté, donnée brute ou temps de restitution non confirmés";return r;
            }
            r.command=direction(initial.raw);r.attempted=true;r.reply=tx.command(r.command,deadline);
            if(r.reply<0){r.lost=true;return r;}
            // Local cancellation does NOT prevent a verified restoration. A lost
            // session or a running engine DOES prevent further commands.
            if(!available.getAsBoolean()){r.interrupted=true;return r;}
            Sample changed=tx.read(deadline);r.after=changed==null?null:changed.raw;
            if(changed==null||!changed.usable()||!available.getAsBoolean()){
                r.interrupted=true;r.detail="Relecture intermédiaire non qualifiée";return r;
            }
            if(r.before.equals(r.after)){r.unchanged=true;r.finalValue=r.after;return r;}
            if(deadline-clock.getAsLong()<1800){r.interrupted=true;r.detail="Fenêtre de restauration insuffisante";return r;}
            r.inverse=inverse(r.command);r.inverseAttempted=true;r.inverseReply=tx.command(r.inverse,deadline);
            if(r.inverseReply<0){r.lost=true;return r;}
            if(!available.getAsBoolean()){r.interrupted=true;return r;}
            Sample restored=tx.read(deadline);r.finalValue=restored==null?null:restored.raw;
            r.restored=restored!=null&&restored.usable()&&r.before.equals(r.finalValue);
        }catch(IOException|RuntimeException e){r.lost=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stopped.getAsBoolean()||!available.getAsBoolean();}
        return r;
    }
}
