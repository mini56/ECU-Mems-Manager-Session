package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.LongSupplier;
/** DDBR3913 single selected consumption procedure; external clamp, no sensor simulation. */
public final class Mems2jCurrentGuided {
    private Mems2jCurrentGuided(){}
    static Mems2jWorkshop.Result run(Mems2jWorkshop.Request q,Mems2jPulseSequence.Single single,Mems2jPulseSequence.Monitor monitor,
        BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress,Consumer<String> trace){
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(q);String stage="DDBR3907";StringBuilder report=new StringBuilder();
        try{
            if(!q.valid()||stop.getAsBoolean())return r;
            progress.accept("1/3 — tension batterie (DDBR3907)");
            Mems2jWorkshop.Result batt=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.BATTERY,0,0));
            report.append(batt.description()).append('\n');trace.accept("DDBR3913 "+batt.description());r.failed|=batt.uncertain();r.interrupted|=batt.interrupted;
            if(!Mems2jInitialCheck.battery(batt)||stop.getAsBoolean())return r;
            stage="DDBR3905";progress.accept("2/3 — moteur arrêté");
            Mems2jWorkshop.Result parked=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.STOPPED_CHECK,0,0));
            report.append(parked.description()).append('\n');trace.accept("DDBR3913 "+parked.description());r.failed|=parked.uncertain();r.interrupted|=parked.interrupted;
            if(!Mems2jInitialCheck.stopped(parked)||stop.getAsBoolean())return r;
            stage="confirmation finale";String label=Mems2jCurrent.OUTPUTS[Mems2jCurrent.index(q.channel)];
            if(Mems2jPulseSequence.ask(q.pulseGate,Mems2jPulseSequence.Stage.CONFIRM,q.channel,true,"3/3 — "+label,monitor,stop,clock,pause,progress)!=Mems2jPulseSequence.Choice.CONFIRM||stop.getAsBoolean()){
                r.interrupted=true;return r;
            }
            if(!monitor.safe()){report.append("Régime nul ou niveau de session non confirmé.\n");return r;}
            stage=label;progress.accept("3/3 — "+label+" · enregistrer I1");
            Mems2jWorkshop.Result current=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.CURRENT_TEST,q.topology,q.channel,q.baselineMa,-1));
            r.timedResult=current.timedResult;r.attempted=current.attempted;r.acknowledged=current.acknowledged;
            r.failed|=current.uncertain();r.interrupted|=current.interrupted;report.append(current.description()).append('\n');trace.accept("DDBR3913 "+current.description());
            r.guidedChildReceived=current.readyForMeasuredCurrent()&&!r.failed&&!r.interrupted&&!stop.getAsBoolean();
        }catch(IOException|RuntimeException e){r.failed=!stop.getAsBoolean();report.append("Interruption : ").append(e.getMessage()).append('\n');}
        finally{q.pulseGate.close();r.interrupted|=stop.getAsBoolean();
            r.detail=(r.guidedChildReceived?"Préconditions reçues et essai terminé ; saisir I1 seulement après confirmation physique":"Parcours incomplet à "+stage)+"\n"+report+"Aucun courant mesuré par l’ECU, aucun verdict global.";}
        return r;
    }
}
