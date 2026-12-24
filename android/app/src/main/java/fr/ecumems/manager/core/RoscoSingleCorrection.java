package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
/** Manual legacy adjustment, one command only; no automatic save or inverse. */
public final class RoscoSingleCorrection {
    private RoscoSingleCorrection(){}
    static int offset(RoscoWorkshop.Action action){
        switch(action){
            case FUEL_TRIM_PLUS:case FUEL_TRIM_MINUS:return 11;
            case IDLE_SPEED_PLUS:case IDLE_SPEED_MINUS:return 19;
            case IGNITION_ADVANCE_PLUS:case IGNITION_ADVANCE_MINUS:return 18;
            default:throw new IllegalArgumentException("Correction");
        }
    }
    static final class Sample{
        final boolean stopped;final Integer raw;
        Sample(boolean stopped,Integer raw){this.stopped=stopped;this.raw=raw;}
        static Sample from(RoscoWorkshop.Action action,byte[] a,byte[] b,long elapsed){
            int offset=offset(action);
            return new Sample(RoscoWorkshop.Safety.from80(a,elapsed).stationary,b!=null&&b.length>offset&&Hex.u(b[0])==b.length?Hex.u(b[offset]):null);
        }
        boolean usable(){return stopped&&raw!=null;}
    }
    interface Transport{
        Sample read(long deadline)throws IOException;
        int command(int code,long deadline)throws IOException;
    }
    public static final class Result{
        final RoscoWorkshop.Action action;
        public Integer before,after;public int reply=-1;
        public boolean attempted,interrupted,lost;
        public String detail="";
        Result(RoscoWorkshop.Action action){this.action=action;}
        public boolean uncertain(){return lost||attempted&&(reply<0||after==null);}
        public String description(){
            return action.label+" : "+(!attempted?"ordre non envoyé":reply<0?"réponse non reçue":"réponse "+Hex.of(Hex.bytes(reply)))+
                " · 7D/"+String.format(java.util.Locale.ROOT,"%02X",offset(action))+" brut "+(before==null?"—":before)+" → "+(after==null?"—":after)+
                (attempted&&after!=null?(before.equals(after)?" · Variation non observée":" · Variation brute relue"):"")+
                (interrupted?" · Interrompu":"")+(detail.isEmpty()?"":" · "+detail)+
                " · Une seule demande, aucune sauvegarde ou inversion automatique. Une variation brute ne certifie ni la valeur physique ni sa persistance."+
                (uncertain()?" · État non confirmé : arrêter et reconnecter avant nouvelle demande.":"");
        }
    }
    static Result run(RoscoWorkshop.Action action,Transport tx,BooleanSupplier stop,LongSupplier clock){
        if(action==null||!action.singleCorrection())throw new IllegalArgumentException("Correction individuelle");
        Result r=new Result(action);long deadline=clock.getAsLong()+6000;
        try{
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            Sample initial=tx.read(deadline);r.before=initial==null?null:initial.raw;
            if(initial==null||!initial.usable()||stop.getAsBoolean()||deadline-clock.getAsLong()<3200){
                r.interrupted=true;r.detail="Moteur arrêté, réception initiale et délai de relecture requis";return r;
            }
            r.attempted=true;r.reply=tx.command(action.on,deadline);
            if(r.reply<0){r.lost=true;return r;}
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            Sample after=tx.read(deadline);
            if(after==null||!after.usable()){r.detail="Relecture non qualifiée";return r;}
            r.after=after.raw;
        }catch(IOException|RuntimeException ex){r.lost=true;r.detail="Échange interrompu : "+ex.getMessage();}
        finally{r.interrupted|=stop.getAsBoolean();}
        return r;
    }
}
