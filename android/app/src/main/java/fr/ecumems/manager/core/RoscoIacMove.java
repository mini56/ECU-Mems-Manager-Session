package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
/** Manual ROSCO FB / FD / FE movement, independent of the reversible workshop test. */
public final class RoscoIacMove {
    private RoscoIacMove(){}
    public static boolean validTarget(int n){return n>=0&&n<=RoscoWorkshop.MAX_POSITION;}
    public static final class Result {
        public int initial=-1,target=-1,last=-1,afterRelease=-1,steps;
        public boolean attempted,released,reached,interrupted,lost;
        public String detail="";
        public boolean uncertain(){return lost||attempted&&(!released||!reached||afterRelease<0);}
        public String description(){
            return "IAC : "+show(initial)+" → cible "+show(target)+" → "+show(last)+" ; pas demandés "+steps+
                (attempted?(released?" · F4 reçu":" · Libération non confirmée")+" · Position après libération "+show(afterRelease):" · Aucun déplacement demandé")+
                (reached?" · Cible relue avant libération":" · Cible non confirmée")+
                (interrupted?" · Interrompu":"")+(detail.isEmpty()?"":" · "+detail)+
                " · Aucun maintien ni sauvegarde automatique. Position ECU, pas une mesure mécanique."+ (uncertain()?" · Vérifier état physique, reconnecter avant nouvelle demande.":"");
        }
        private static String show(int n){return n<0?"—":Integer.toString(n);}
    }
    private static boolean safe(RoscoWorkshop.StepperTransport tx)throws IOException{
        RoscoWorkshop.Safety s=tx.sample();return s!=null&&s.stationary&&s.tps>=0&&s.tps<=254;
    }
    static Result run(RoscoWorkshop.Action action,int target,RoscoWorkshop.StepperTransport tx,BooleanSupplier stop,LongSupplier clock){
        if(action==null||!action.manualIac()||action==RoscoWorkshop.Action.IAC_TARGET&&!validTarget(target))throw new IllegalArgumentException("IAC");
        Result r=new Result();long until=clock.getAsLong()+RoscoWorkshop.STEPPER_DEADLINE_MS;
        try{
            if(stop.getAsBoolean())return r;
            r.initial=r.last=tx.position();
            if(!validTarget(r.initial)||!safe(tx)){r.detail="Position initiale ou conditions non qualifiées";return r;}
            r.target=action==RoscoWorkshop.Action.IAC_TARGET?target:r.initial+(action==RoscoWorkshop.Action.IAC_OPEN?1:-1);
            if(!validTarget(r.target)){r.detail="Butée de la plage 0–180";return r;}
            while(r.last!=r.target&&r.steps<RoscoWorkshop.MAX_POSITION){
                if(stop.getAsBoolean()||clock.getAsLong()>=until||!safe(tx)||stop.getAsBoolean()){r.interrupted=true;break;}
                boolean opening=r.target>r.last;int expected=r.last+(opening?1:-1);
                r.attempted=true;r.steps++;tx.step(opening);r.last=tx.position();
                if(r.last!=expected||!safe(tx)){r.detail="Progression ou conditions non confirmées";break;}
            }
            r.reached=r.last==r.target&&!stop.getAsBoolean()&&r.detail.isEmpty();
        }catch(IOException|RuntimeException ex){r.lost=true;r.detail="Échange interrompu : "+ex.getMessage();}
        finally{
            if(r.attempted){
                try{r.released=tx.release();if(r.released&&!stop.getAsBoolean()){int n=tx.position();if(validTarget(n))r.afterRelease=n;}}
                catch(IOException|RuntimeException ex){r.lost=true;}
            }
            r.interrupted|=stop.getAsBoolean()||clock.getAsLong()>=until;
        }
        return r;
    }
}
