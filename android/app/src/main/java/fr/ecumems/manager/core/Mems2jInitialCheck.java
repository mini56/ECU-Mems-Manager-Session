package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.LongSupplier;

/** DDBR3901 partial constructor path, four fresh qualified stages.
 * No global health verdict or automatic next active test. */
public final class Mems2jInitialCheck {
    private Mems2jInitialCheck(){}
    static boolean battery(Mems2jWorkshop.Result r){
        return r!=null&&!r.uncertain()&&!r.interrupted&&r.samples==3&&r.observationMs>=500&&r.minMv>=11000;
    }
    static boolean stopped(Mems2jWorkshop.Result r){
        return r!=null&&!r.uncertain()&&!r.interrupted&&r.engineStopped&&r.samples>=2&&r.observationMs>=500;
    }
    static boolean selfTest(Mems2jWorkshop.Result r){
        return r!=null&&!r.uncertain()&&!r.interrupted&&r.acknowledged&&Mems2jSelfTest.known(r.rawSelfTest);
    }
    static boolean faults(Mems2jWorkshop.Result r){
        return r!=null&&!r.uncertain()&&!r.interrupted&&r.faultComplete;
    }
    public static Mems2jWorkshop.Action[] followUps(){
        return new Mems2jWorkshop.Action[]{Mems2jWorkshop.Action.COIL_SEQUENCE,Mems2jWorkshop.Action.INJECTOR_SEQUENCE,
            Mems2jWorkshop.Action.CURRENT_TEST,Mems2jWorkshop.Action.CRANK,Mems2jWorkshop.Action.IGNITION_SWITCH,
            Mems2jWorkshop.Action.TPS,Mems2jWorkshop.Action.AC_SWITCH,Mems2jWorkshop.Action.TACH_CYCLE,Mems2jWorkshop.Action.TEMP_GAUGE};
    }
    private static void collect(Mems2jWorkshop.Result parent,Mems2jWorkshop.Result child,StringBuilder details,Consumer<String> trace){
        parent.attempted|=child.attempted;parent.acknowledged|=child.acknowledged;
        parent.failed|=child.uncertain();parent.interrupted|=child.interrupted;
        String description=child.description();details.append(description).append('\n');trace.accept("DDBR3901 "+description);
    }
    static Mems2jWorkshop.Result run(Mems2jWorkshop.Request request,Mems2jPulseSequence.Single single,Mems2jPulseSequence.Monitor monitor,
        BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress,Consumer<String> trace){
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(request);StringBuilder details=new StringBuilder();String stage="DDBR3907";
        if(!request.valid())return r;
        try{
            if(stop.getAsBoolean())return r;
            progress.accept("Bilan 1/4 — tension batterie acquise");
            Mems2jWorkshop.Result child=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.BATTERY,0,0));
            collect(r,child,details,trace);if(!battery(child)||stop.getAsBoolean())return r;
            stage="DDBR3905";progress.accept("Bilan 2/4 — confirmation du moteur arrêté");
            child=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.STOPPED_CHECK,0,0));
            collect(r,child,details,trace);if(!stopped(child)||stop.getAsBoolean())return r;
            stage="DDBR4406";
            Mems2jPulseSequence.Choice confirmation=Mems2jPulseSequence.ask(request.pulseGate,Mems2jPulseSequence.Stage.CONFIRM,0,true,
                "Bilan 3/4 — confirmer la demande checksum ROM C8",monitor,stop,clock,pause,progress);
            if(confirmation!=Mems2jPulseSequence.Choice.CONFIRM||stop.getAsBoolean()){r.interrupted=true;return r;}
            child=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.ROM_TEST,0,0));
            collect(r,child,details,trace);if(!selfTest(child)||stop.getAsBoolean())return r;
            stage="DDBR3900";progress.accept("Bilan 4/4 — nouvelle lecture DTC");
            child=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.FAULT_SUMMARY,0,0));
            collect(r,child,details,trace);r.initialComplete=faults(child)&&!stop.getAsBoolean();
        }catch(IOException|RuntimeException e){r.failed=!stop.getAsBoolean();details.append("Interruption : ").append(e.getMessage()).append('\n');}
        finally{
            request.pulseGate.close();r.interrupted|=stop.getAsBoolean();
            r.detail=(r.initialComplete?"Quatre étapes reçues":"Bilan incomplet à l’étape "+stage)+"\n"+details+
                "Séquence constructeur partielle. Aucun verdict global, aucun effacement, aucune suite automatique.";
        }
        return r;
    }
}
