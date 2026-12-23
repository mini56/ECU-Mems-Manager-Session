package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;

/** Bounded, stationary host test from Mems222::runLegacyStepperCycle. */
public final class RoscoWorkshop {
    private RoscoWorkshop(){}
    public static final int MAX_POSITION=0xB4,TRAVEL=3;
    public static final long STEPPER_DEADLINE_MS=30000,MAX_SAMPLE_MS=400;
    public static final class Safety {
        public final boolean stationary;public final int tps;
        private Safety(boolean stationary,int tps){this.stationary=stationary;this.tps=tps;}
        public static Safety from80(byte[] p,long elapsedMs){
            if(p==null||p.length<=25||Hex.u(p[0])!=p.length)return new Safety(false,-1);
            int tps=Hex.u(p[9]);
            return new Safety(elapsedMs>=0&&elapsedMs<=MAX_SAMPLE_MS&&p[1]==0&&p[2]==0&&p[25]==0,tps);
        }
    }
    interface StepperTransport {
        int position()throws IOException;
        Safety sample()throws IOException;
        void step(boolean opening)throws IOException;
        boolean release()throws IOException;
    }
    public static final class StepperResult {
        public boolean attempted,released,restored,complete,communicationLost,interrupted;
        public int initial=-1,target=-1,position=-1,outward,returning,tpsInitial=-1,tpsTarget=-1,tpsReturned=-1,tpsMin=-1,tpsMax=-1;
        public String detail="";
        public boolean uncertain(){return communicationLost||(attempted&&(!released||!restored));}
        public String description(){
            String positions=initial<0?"": " · Position "+initial+" → "+target+" → "+(position<0?"--":position);
            String outcome=complete?"Cycle terminé : position initiale relue avant libération":interrupted?"Test interrompu":attempted?"Cycle non concluant":"Test non exécuté";
            String tps=tpsMin<0?"":" · TPS reçu "+tpsMin+" à "+tpsMax+" (brut)";
            String release=attempted?(released?" · Libération confirmée":" · Libération NON CONFIRMÉE"):"";
            String warning=uncertain()?" · Arrêt du diagnostic, contrôle physique nécessaire":"";
            return outcome+positions+tps+release+(detail.isEmpty()?"":" · "+detail)+warning;
        }
    }
    private static final class StepperCycle {
        final StepperTransport transport;final BooleanSupplier stopped;final LongSupplier clock;
        final long deadline;final StepperResult r=new StepperResult();
        Safety sample;
        StepperCycle(StepperTransport transport,BooleanSupplier stopped,LongSupplier clock){
            this.transport=transport;this.stopped=stopped;this.clock=clock;this.deadline=clock.getAsLong()+STEPPER_DEADLINE_MS;
        }
        boolean stop(){
            if(!stopped.getAsBoolean()&&clock.getAsLong()<deadline)return false;
            r.interrupted=true;r.detail="Arrêt ou durée maximale";return true;
        }
        boolean fresh()throws IOException{
            if(stop())return false;
            sample=transport.sample();
            if(stop())return false;
            if(sample==null||!sample.stationary||sample.tps<0||sample.tps>254){
                r.interrupted=true;r.detail="Régime nul, vilebrequin arrêté et TPS valide requis";return false;
            }
            if(r.tpsMin<0||sample.tps<r.tpsMin)r.tpsMin=sample.tps;
            if(r.tpsMax<0||sample.tps>r.tpsMax)r.tpsMax=sample.tps;
            return true;
        }
        boolean go(int target,boolean outward)throws IOException{
            for(int i=0;i<TRAVEL&&r.position!=target;i++){
                if(stop())return false;
                int prior=r.position;boolean opening=target>prior;
                r.attempted=true;if(outward)r.outward++;else r.returning++;
                transport.step(opening);
                if(stop())return false;
                r.position=transport.position();
                if(r.position<0||r.position>MAX_POSITION||
                    (opening?(r.position<=prior||r.position>target):(r.position>=prior||r.position<target))){
                    r.detail="Position non conforme à la progression demandée";return false;
                }
                if(!fresh())return false;
            }
            return r.position==target;
        }
        StepperResult run(){
            try{
                if(stop())return r;
                int pos=transport.position();
                if(pos<0||pos>MAX_POSITION){r.detail="Position initiale hors plage";return r;}
                if(!fresh())return r;
                r.initial=r.position=pos;r.tpsInitial=sample.tps;
                r.target=pos<=MAX_POSITION-TRAVEL?pos+TRAVEL:pos-TRAVEL;
                if(go(r.target,true)){
                    r.tpsTarget=sample.tps;
                    if(go(r.initial,false)){r.restored=true;r.tpsReturned=sample.tps;}
                }
            }catch(IOException|RuntimeException e){
                r.communicationLost=true;r.detail="Échange interrompu : "+e.getMessage();
            }finally{
                if(r.attempted){
                    try{r.released=transport.release();}
                    catch(IOException|RuntimeException e){r.released=false;}
                }
                if(stopped.getAsBoolean()||clock.getAsLong()>=deadline)r.interrupted=true;
                r.complete=r.attempted&&r.restored&&r.released&&!r.interrupted&&!r.communicationLost;
            }
            return r;
        }
    }
    static StepperResult stepper(StepperTransport transport,BooleanSupplier stopped,LongSupplier clock){
        return new StepperCycle(transport,stopped,clock).run();
    }
}
