package fr.ecumems.manager.core;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
/** DDBR8002: only the five verified one-letter orders with dependency K.
 * The order ID is a TestBook scheduler reference, never a serial command. */
public final class Mems2jSchedulerK {
    private Mems2jSchedulerK(){}
    static final int[] IDS={19,22,23,35,36};
    static final Mems2jWorkshop.Action[] TARGETS={
        Mems2jWorkshop.Action.INJECTOR_SEQUENCE,Mems2jWorkshop.Action.AC_SWITCH,Mems2jWorkshop.Action.TPS,
        Mems2jWorkshop.Action.IGNITION_SWITCH,Mems2jWorkshop.Action.COIL_SEQUENCE};
    public static boolean valid(int index){return index>=0&&index<TARGETS.length;}
    public static Mems2jWorkshop.Action target(int index){if(!valid(index))throw new IllegalArgumentException("Ordre non établi");return TARGETS[index];}
    public static String[] labels(){String[] a=new String[TARGETS.length];for(int i=0;i<a.length;i++)a[i]=TARGETS[i].label+" (ordre "+IDS[i]+")";return a;}
    static Mems2jWorkshop.Result run(Mems2jWorkshop.Request q,Mems2jPulseSequence.Single single,BooleanSupplier stop,Consumer<String> progress,Consumer<String> trace){
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(q);String stage="DDBR3907";StringBuilder report=new StringBuilder();
        try{
            if(!q.valid()||stop.getAsBoolean())return r;
            report.append("Ordre interne ").append(IDS[q.channel]).append(" / dépendance K — ").append(target(q.channel).label).append('\n');
            progress.accept("1/2 — DDBR3907 tension batterie");
            Mems2jWorkshop.Result batt=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.BATTERY,0,0));
            report.append(batt.description()).append('\n');trace.accept("DDBR8002 "+batt.description());r.failed|=batt.uncertain();r.interrupted|=batt.interrupted;
            if(!Mems2jInitialCheck.battery(batt)||stop.getAsBoolean())return r;
            stage="DDBR3905";progress.accept("2/2 — confirmation du moteur arrêté");
            Mems2jWorkshop.Result parked=single.execute(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.STOPPED_CHECK,0,0));
            report.append(parked.description()).append('\n');trace.accept("DDBR8002 "+parked.description());r.failed|=parked.uncertain();r.interrupted|=parked.interrupted;
            r.schedulerReady=Mems2jInitialCheck.stopped(parked)&&!stop.getAsBoolean();
        }catch(RuntimeException e){r.failed=!stop.getAsBoolean();report.append("Interruption : ").append(e.getMessage()).append('\n');}
        finally{r.interrupted|=stop.getAsBoolean();r.detail=(r.schedulerReady?"Préconditions K qualifiées ; test final proposé":"Préconditions incomplètes à "+stage)+"\n"+report+
            "Sélection manuelle ; aucune commande de test envoyée par le planificateur. Le test final conserve ses propres préconditions.";}
        return r;
    }
}
