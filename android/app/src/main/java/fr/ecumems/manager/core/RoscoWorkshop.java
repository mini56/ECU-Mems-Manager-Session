package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;

/** Bounded, stationary host test from Mems222::runLegacyStepperCycle. */
public final class RoscoWorkshop {
    private RoscoWorkshop(){}
    /** Existing ROSCO actuator on/off pairs, from librosco-x64/rosco.h.
     * Each selection owns one timed transaction; there is no firmware gate.
     */
    public enum Action {
        STEPPER("Moteur pas à pas",0,0),
        FUEL_PUMP("Pompe à carburant",0x11,0x01),
        PTC("Relais PTC",0x12,0x02),
        AC("Relais climatisation",0x13,0x03),
        PURGE("Électrovanne de purge",0x18,0x08),
        LAMBDA_HEATER("Chauffage lambda",0x19,0x09),
        BOOST("Électrovanne de suralimentation",0x1b,0x0b),
        FAN1("Ventilateur 1",0x1d,0x0d),
        FAN2("Ventilateur 2",0x1e,0x0e),
        FAN3("Ventilateur 3",0x6f,0x67),
        GAUGE_MIN("Jauge de température — minimum",0x00,0xf4),
        GAUGE_MAX("Jauge de température — maximum",0x10,0xf4),
        TACHOMETER("Compte-tours",0x6b,0xf4);
        public final String label;final int on,off;
        Action(String label,int on,int off){this.label=label;this.on=on;this.off=off;}
        public boolean instrument(){return this==GAUGE_MIN||this==GAUGE_MAX||this==TACHOMETER;}
        public boolean supportedBy(boolean mems19){return this==TACHOMETER?mems19:(this==GAUGE_MIN||this==GAUGE_MAX)?!mems19:true;}
        @Override public String toString(){return label;}
    }
    public static final long OUTPUT_DURATION_MS=1000;
    interface OutputTransport {
        Safety sample()throws IOException;
        int on(Action action)throws IOException;
        int off(Action action)throws IOException;
        boolean release()throws IOException;
        void pause(int millis)throws IOException;
    }
    public static final class OutputResult {
        public final Action action;
        public boolean attempted,onReceived,offReceived,released,interrupted,communicationLost;
        public int onReply=-1,offReply=-1;
        public String detail="";
        OutputResult(Action action){this.action=action;}
        public boolean complete(){return attempted&&onReceived&&offReceived&&released&&!interrupted&&!communicationLost;}
        public boolean uncertain(){return communicationLost||(attempted&&(!offReceived||!released));}
        public String description(){
            return action.label+" : "+(!attempted?"test non exécuté":complete()?"échanges ON/OFF et libération reçus":interrupted?"test interrompu":"test non concluant")+
                (attempted?(released?" · Libération confirmée":" · Libération NON CONFIRMÉE"):"")+
                (attempted&&!offReceived?" · Arrêt individuel non confirmé":"")+
                (detail.isEmpty()?"":" · "+detail)+
                (attempted?" · Contrôler le fonctionnement physique de l’organe.":"")+
                (uncertain()?" · Arrêt du diagnostic, contrôle physique nécessaire.":"");
        }
    }
    static OutputResult output(Action action,OutputTransport transport,BooleanSupplier stopped,LongSupplier clock){
        if(action==null||action==Action.STEPPER||action.instrument())throw new IllegalArgumentException("Timed output");
        OutputResult r=new OutputResult(action);
        try{
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            Safety sample=transport.sample();
            if(stopped.getAsBoolean()||sample==null||!sample.stationary){
                r.interrupted=true;r.detail="Moteur arrêté et mesure 80 récente requis";return r;
            }
            // Bound duration from command emission, not a delayed response.
            long deadline=clock.getAsLong()+OUTPUT_DURATION_MS;
            r.attempted=true;r.onReply=transport.on(action);r.onReceived=r.onReply>=0;
            while(r.onReceived&&!stopped.getAsBoolean()&&clock.getAsLong()<deadline)
                transport.pause((int)Math.min(25,Math.max(1,deadline-clock.getAsLong())));
            r.interrupted=stopped.getAsBoolean();
        }catch(IOException|RuntimeException e){r.communicationLost=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{
            if(r.attempted){
                try{r.offReply=transport.off(action);r.offReceived=r.offReply>=0;}
                catch(IOException|RuntimeException e){r.offReceived=false;}
                // Always execute global release even after a missing OFF reply.
                try{r.released=transport.release();}
                catch(IOException|RuntimeException e){r.released=false;}
            }
            r.interrupted|=stopped.getAsBoolean();
        }
        return r;
    }
    /** Exact instrument interlock from Mems218::instrumentSafeSample. */
    public static final long INSTRUMENT_DURATION_MS=1500;
    public static boolean instrumentSafe(byte[] a,byte[] b,long elapsedMs,boolean mems19,boolean qualifiedNa){
        if(!Safety.from80(a,elapsedMs).stationary||b==null||b.length<=1||Hex.u(b[0])!=b.length)return false;
        int ignition=Hex.u(b[1]);boolean haveOff=a.length>27;
        boolean offZero=haveOff&&Hex.u(a[27])==0;
        if(ignition!=1&&!(mems19&&ignition==64&&offZero))return false;
        return !qualifiedNa||offZero;
    }
    interface InstrumentTransport {
        boolean safe(long budgetMs)throws IOException;
        int start(Action action)throws IOException;
        boolean release()throws IOException;
        void pause(int millis)throws IOException;
    }
    public static final class InstrumentResult {
        public final Action action;
        public boolean attempted,accepted,released,interrupted,communicationLost;
        public int startReply=-1,safetyReads;
        public String detail="";
        InstrumentResult(Action action){this.action=action;}
        public boolean complete(){return attempted&&accepted&&released&&!interrupted&&!communicationLost;}
        public boolean uncertain(){return communicationLost||(attempted&&(!accepted||!released));}
        public String description(){
            return action.label+" : "+(!attempted?"test non exécuté":complete()?"commande et libération acquittées":interrupted?"test interrompu":"test non concluant")+
                (attempted?(released?" · Retour au mode normal acquitté":" · Retour au mode normal NON CONFIRMÉ"):"")+
                (detail.isEmpty()?"":" · "+detail)+(attempted?" · Contrôler visuellement l’instrument.":"")+
                (uncertain()?" · Arrêt du diagnostic.":"");
        }
    }
    static InstrumentResult instrument(Action action,boolean mems19,InstrumentTransport transport,BooleanSupplier stopped,LongSupplier clock){
        if(action==null||!action.instrument())throw new IllegalArgumentException("Instrument");
        InstrumentResult r=new InstrumentResult(action);
        try{
            if(!action.supportedBy(mems19)){r.detail="Commande d’instrument incompatible avec le transport";return r;}
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            boolean safe=transport.safe(MAX_SAMPLE_MS);r.safetyReads++;
            if(!safe||stopped.getAsBoolean()){r.interrupted=true;r.detail="Contact, moteur arrêté et mesures fraîches requis";return r;}
            long end=clock.getAsLong()+INSTRUMENT_DURATION_MS;
            r.attempted=true;r.startReply=transport.start(action);r.accepted=r.startReply==0;
            while(r.accepted&&!stopped.getAsBoolean()&&clock.getAsLong()<end){
                // Only worker-owned safety snapshots, not the general polling loop.
                transport.pause((int)Math.min(50,Math.max(1,end-clock.getAsLong())));
                if(stopped.getAsBoolean()||clock.getAsLong()>=end)break;
                long budget=Math.min(MAX_SAMPLE_MS,end-clock.getAsLong());
                if(budget<=0)break;
                safe=transport.safe(budget);r.safetyReads++;
                if(!safe){r.interrupted=true;r.detail="Interverrouillage moteur/contact perdu";break;}
            }
        }catch(IOException|RuntimeException e){r.communicationLost=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{
            if(r.attempted)try{r.released=transport.release();}catch(IOException|RuntimeException e){r.released=false;}
            r.interrupted|=stopped.getAsBoolean();
        }
        return r;
    }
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
