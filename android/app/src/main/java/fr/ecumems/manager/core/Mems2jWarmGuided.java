package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.LongSupplier;
/** DDBR2907 / 3906 / 4301: same serial owner, fresh typed evidence,
 * explicit child confirmation, no automatic repetition or global verdict. */
public final class Mems2jWarmGuided {
    private Mems2jWarmGuided(){}
    public static final String[] TARGETS={"MAP — moins de 100 miles","MAP — 100 à 500 miles","MAP — plus de 500 miles","Ralenti et pas à pas (B2)","Butée de papillon (B5)"};
    public static boolean b5(int target){return target==4||target>=8&&target<=10;}
    public static boolean valid(int profile,int target){return profile>=0&&profile<3&&target>=0&&target<=10&&!(profile==2&&b5(target));}
    public static int withMileage(int target,int band){if((target!=3&&target!=4)||band<0||band>2)throw new IllegalArgumentException("Parcours / kilométrage");return (target==3?5:8)+band;}
    public static String label(int target){return target<5?TARGETS[target]:TARGETS[b5(target)?4:3]+" — "+Mems2jVehicleReferences.BANDS[target-(b5(target)?8:5)];}
    static Mems2jWorkshop.Request child(int profile,int target){
        if(!valid(profile,target))throw new IllegalArgumentException("Profil / test non applicable");
        if(target>=5){boolean adjustment=b5(target);int ref=Mems2jVehicleReferences.encode(profile,target-(adjustment?8:5));return new Mems2jWorkshop.Request(adjustment?Mems2jWorkshop.Action.IDLE_B5:Mems2jWorkshop.Action.IDLE_STEPPER,ref,adjustment?0:Mems2jVehicleReferences.stepLimit(profile));}
        if(target==3)return new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_STEPPER,0,new int[]{50,25,13}[profile]);
        if(target==4)return new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_B5,0,0);
        int map=profile==0?(target==2?1:0):profile==1?4+target:3;
        return new Mems2jWorkshop.Request(Mems2jWorkshop.Action.MAP,0,map);
    }
    static boolean thermalAndRunning(Mems2jFaultClear.Exchange tx,BooleanSupplier stop,int profile)throws IOException{
        int eng=Hex.u(Mems2jThermal.read(tx,stop,0x14,3)[2]);
        int rpm=(short)KwpCodec.word(Mems2jThermal.read(tx,stop,0x09,4),2);
        int sync=Hex.u(Mems2jThermal.read(tx,stop,0x11,3)[2]);
        int ect=Mems2jThermal.temperature(Mems2jThermal.read(tx,stop,0x01,4));
        int oil=Mems2jThermal.temperature(Mems2jThermal.read(tx,stop,0x02,4));
        return !stop.getAsBoolean()&&(eng&16)!=0&&rpm>=600&&(sync&1)==0&&ect>=Mems2jThermal.ECT[profile]&&oil>=Mems2jThermal.OIL[profile];
    }
    static boolean accepted(Mems2jWorkshop.Result r){return r!=null&&!r.uncertain()&&!r.interrupted;}
    static Mems2jWorkshop.Result run(Mems2jWorkshop.Request q,Mems2jPulseSequence.Single single,Mems2jPulseSequence.Monitor monitor,
        BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress,Consumer<String> trace){
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(q);String stage="DDBR3906";StringBuilder report=new StringBuilder();
        try{
            if(!q.valid()||stop.getAsBoolean())return r;
            progress.accept("1/3 — DDBR3906 synchronisation moteur");
            Mems2jWorkshop.Result cam=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.CAM_CHECK,0,0));
            report.append(cam.description()).append('\n');trace.accept("DDBR2907 "+cam.description());
            r.failed|=cam.uncertain();r.interrupted|=cam.interrupted;
            if(!accepted(cam)||!cam.camSynchronized||stop.getAsBoolean())return r;
            stage="DDBR4301";progress.accept("2/3 — mise en température");
            Mems2jWorkshop.Result warm=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.WARMUP,0,q.topology));
            report.append(warm.description()).append('\n');trace.accept("DDBR2907 "+warm.description());
            r.failed|=warm.uncertain();r.interrupted|=warm.interrupted;
            if(!accepted(warm)||!warm.warmReached||stop.getAsBoolean())return r;
            stage="confirmation finale";Mems2jWorkshop.Request target=child(q.topology,q.channel);
            if(Mems2jPulseSequence.ask(q.pulseGate,Mems2jPulseSequence.Stage.CONFIRM,0,true,"3/3 — "+target.action.label,monitor,stop,clock,pause,progress)!=Mems2jPulseSequence.Choice.CONFIRM||stop.getAsBoolean()){
                r.interrupted=true;return r;
            }
            // Revalidate after the actual answer even if it arrived before the first periodic read.
            if(!monitor.safe()){report.append("Conditions moteur chaud / synchronisation perdues.\n");return r;}
            stage=target.action.label;progress.accept("3/3 — "+stage);
            Mems2jWorkshop.Result finalResult=single.execute(target);r.attempted=finalResult.attempted;r.acknowledged=finalResult.acknowledged;
            r.failed|=finalResult.uncertain();r.interrupted|=finalResult.interrupted;
            if(!r.failed&&!r.interrupted)r.idleAdvice=finalResult.idleAdvice;
            report.append(finalResult.description()).append('\n');trace.accept("DDBR2907 "+finalResult.description());
            r.guidedChildReceived=accepted(finalResult)&&!stop.getAsBoolean();
        }catch(IOException|RuntimeException e){r.failed=!stop.getAsBoolean();report.append("Échange interrompu : ").append(e.getMessage()).append('\n');}
        finally{q.pulseGate.close();r.interrupted|=stop.getAsBoolean();
            r.detail=(r.guidedChildReceived?"Étapes préalables qualifiées, résultat du test final reçu":"Parcours interrompu ou incomplet à "+stage)+"\n"+report+
                "Le résultat du test final reste indépendant ; aucun verdict global ou réglage automatique.";}
        return r;
    }
}
