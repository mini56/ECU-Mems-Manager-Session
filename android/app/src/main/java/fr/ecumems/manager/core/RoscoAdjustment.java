package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.function.BooleanSupplier;

/** Explicit legacy 0F/81 writes, separate from actuator tests and DTC clearing. */
public final class RoscoAdjustment {
    private RoscoAdjustment(){}
    interface Transport{
        boolean stationary()throws IOException;
        int command(RoscoWorkshop.Action action)throws IOException;
        RoscoSample readback()throws IOException;
    }
    private static final String[][] FIELDS={
        {"injection_correction_us","Correction injection (µs)"},
        {"lambda_feedback_percent","Correction lambda (%)"},
        {"ignition_adjustment_deg","Correction avance (°)"},
        {"idle_hot_steps","Ralenti chaud (pas)"},
        {"learn_count","Compteur apprentissage"},
        {"tps_ref1","Référence TPS 1"},{"tps_ref2","Référence TPS 2"},
        {"tps_ref3","Référence TPS 3"},{"tps_ref4","Référence TPS 4"}
    };
    public static final class Result{
        public final RoscoWorkshop.Action action;
        public final RoscoSample before;
        public RoscoSample after;
        public int reply=-1;
        public boolean attempted,communicationLost,readbackComplete,interrupted;
        public String detail="";
        Result(RoscoWorkshop.Action action,RoscoSample before){this.action=action;this.before=before;}
        public boolean acknowledged(){return attempted&&reply==0;}
        public boolean uncertain(){return communicationLost||(attempted&&(reply<0||!readbackComplete));}
        public String comparison(){
            if(before==null||after==null)return "Comparaison indisponible.";
            StringBuilder b=new StringBuilder();int count=0;
            for(String[] f:FIELDS){
                Double a=before.values().get(f[0]),z=after.values().get(f[0]);
                if(a==null||z==null)continue;
                if(count++>0)b.append(" ; ");
                b.append(f[1]).append(" : ").append(a).append(" → ").append(z);
            }
            return count==0?"Aucune valeur d’adaptation comparable.":b.toString();
        }
        public String description(){
            return action.label+" : "+(!attempted?"commande non exécutée":reply<0?"réponse non reçue":acknowledged()?"acquittement 00 reçu":"réponse "+Hex.of(Hex.bytes(reply))+" ; acquittement non confirmé")
                +(attempted?(readbackComplete?" · Relecture 80/7D reçue":" · Relecture incomplète"):"")
                +(interrupted?" · Demande interrompue (aucune annulation après émission)":"")
                +(detail.isEmpty()?"":" · "+detail)
                +(attempted?"\n"+comparison()+"\nL’acquittement et les mesures ne prouvent pas l’écriture persistante ou la remise à zéro de toutes les adaptations.":"")
                +(uncertain()?" · Arrêt du diagnostic, aucune répétition automatique.":"");
        }
    }
    static Result run(RoscoWorkshop.Action action,RoscoSample before,Transport tx,BooleanSupplier stopped){
        if(action==null||!action.adjustment())throw new IllegalArgumentException("Adaptations");
        Result r=new Result(action,before);
        try{
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            if(before==null||!tx.stationary()){
                r.detail="Moteur arrêté et lecture récente requis";return r;
            }
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            r.attempted=true;r.reply=tx.command(action);
            if(r.reply<0){r.communicationLost=true;return r;}
            r.after=tx.readback();
            r.readbackComplete=r.after!=null&&!r.after.frame80.isEmpty()&&!r.after.frame7d.isEmpty();
        }catch(RoscoSession.PartialReadException e){
            r.after=e.sample;r.communicationLost=true;r.detail="Relecture partielle : "+e.getMessage();
        }catch(IOException|RuntimeException e){
            r.communicationLost=true;r.detail="Échange interrompu : "+e.getMessage();
        }finally{r.interrupted|=stopped.getAsBoolean();}
        return r;
    }
}
