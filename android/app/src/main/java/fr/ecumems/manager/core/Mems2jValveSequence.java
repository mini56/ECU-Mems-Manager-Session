package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.LongSupplier;
/** DDBR5904 / 5501 / 5502 on the existing bounded activation and release.
 * Electrical acknowledgements and human acoustic observations are distinct. */
public final class Mems2jValveSequence {
    private Mems2jValveSequence(){}
    static Mems2jWorkshop.Request child(Mems2jWorkshop.Action action,int index){
        if(action==Mems2jWorkshop.Action.VIS_ACOUSTIC&&index>=1&&index<=2)
            return new Mems2jWorkshop.Request(index==1?Mems2jWorkshop.Action.VIS1:Mems2jWorkshop.Action.VIS2,0,1);
        if(action==Mems2jWorkshop.Action.PURGE_ACOUSTIC&&index>=1&&index<=5||action==Mems2jWorkshop.Action.PURGE_HALF&&index==1)
            return new Mems2jWorkshop.Request(Mems2jWorkshop.Action.PURGE,0,5000);
        throw new IllegalArgumentException("Cycle inconnu");
    }
    static boolean releaseAccepted(Mems2jTimedOutput.Result t,boolean purge){
        return t!=null&&t.acknowledged&&t.releaseAck&&!t.uncertain()&&!t.interrupted&&
            (t.beforeRelease==Mems2jTimedOutput.State.UNKNOWN||t.beforeRelease==(purge?Mems2jTimedOutput.State.PARAMETER:Mems2jTimedOutput.State.ON))&&
            (t.afterRelease==Mems2jTimedOutput.State.NORMAL||t.afterRelease==Mems2jTimedOutput.State.UNKNOWN);
    }
    static Mems2jWorkshop.Result run(Mems2jWorkshop.Request q,Mems2jPulseSequence.Single single,Mems2jPulseSequence.Monitor monitor,
        BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress,Consumer<String> trace){
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(q);StringBuilder report=new StringBuilder();String reason="Parcours incomplet";
        boolean vis=q.action==Mems2jWorkshop.Action.VIS_ACOUSTIC,half=q.action==Mems2jWorkshop.Action.PURGE_HALF;
        String card=vis?"DDBR5904":half?"DDBR5502":"DDBR5501";
        int count=vis?2:half?1:5,index=1,completed=0;
        try{
            if(!q.valid()||stop.getAsBoolean())return r;
            while(index<=count&&!stop.getAsBoolean()){
                String label=vis?"VIS/VVC "+index:half?"Purge 50 %":"Purge cycle "+index+"/5";
                // Confirm each VIS way or each five-cycle purge group.
                if(vis||index==1){
                    if(Mems2jPulseSequence.ask(q.pulseGate,Mems2jPulseSequence.Stage.CONFIRM,index,index==count,
                        "Confirmer "+(vis||half?label:"les cinq cycles de purge à 50 %"),monitor,stop,clock,pause,progress)!=Mems2jPulseSequence.Choice.CONFIRM){r.interrupted=true;return r;}
                }
                if(stop.getAsBoolean()||!monitor.safe()){reason="Conditions moteur arrêté / session perdues";return r;}
                progress.accept(label+" · activation puis libération");
                Mems2jWorkshop.Result x=single.execute(child(q.action,index));Mems2jTimedOutput.Result t=x.timedResult;
                if(t!=null){r.attempted|=t.attempted;r.acknowledged|=t.acknowledged;}
                r.failed|=x.uncertain();r.interrupted|=x.interrupted;
                report.append(label).append(" : ").append(x.description()).append('\n');trace.accept(card+" "+label+" "+x.description());
                if(!releaseAccepted(t,!vis)||stop.getAsBoolean()){reason="Activation ou retour normal non qualifié ; aucun nouveau cycle";return r;}
                if(t.afterRelease==Mems2jTimedOutput.State.UNKNOWN){
                    if(Mems2jPulseSequence.ask(q.pulseGate,Mems2jPulseSequence.Stage.CONFIRM,index,index==count,
                        "Retour logique non relu — confirmer le retour physique normal de "+label,monitor,stop,clock,pause,progress)!=Mems2jPulseSequence.Choice.CONFIRM){
                        r.interrupted=true;reason="Retour physique non confirmé";return r;
                    }
                    report.append("Retour physique déclaré normal pour ").append(label).append('\n');
                }
                completed++;
                if(half){reason="Demande 50 % et libération reçues ; rapport cyclique physique non mesuré";return r;}
                if(!vis&&index<count){index++;continue;}
                String acousticLabel=vis?label:"Cinq cycles de purge";
                Mems2jPulseSequence.Choice audio=Mems2jPulseSequence.ask(q.pulseGate,Mems2jPulseSequence.Stage.AUDIBLE,index,index==count,
                    acousticLabel+" — clic(s) réellement entendu(s) ?",monitor,stop,clock,pause,progress);
                if(audio!=Mems2jPulseSequence.Choice.HEARD&&audio!=Mems2jPulseSequence.Choice.NOT_HEARD){r.interrupted=true;return r;}
                boolean heard=audio==Mems2jPulseSequence.Choice.HEARD;
                String outcome=acousticLabel+" : "+(heard?"clic(s) déclaré(s) entendu(s)":"clic(s) non confirmé(s)");report.append(outcome).append('\n');trace.accept(card+" "+outcome);
                Mems2jPulseSequence.Choice next=Mems2jPulseSequence.ask(q.pulseGate,vis?Mems2jPulseSequence.Stage.INJECTOR_NEXT:Mems2jPulseSequence.Stage.COIL_REPEAT,index,index==count,
                    outcome+" · "+(vis?"Répéter cette voie ?":"Répéter les cinq cycles ?"),monitor,stop,clock,pause,progress);
                if(next==Mems2jPulseSequence.Choice.REPEAT){if(!vis)index=1;continue;}
                if(next==Mems2jPulseSequence.Choice.FINISH){r.valveLastPost=!vis&&!heard;reason="Parcours terminé";return r;}
                if(next==Mems2jPulseSequence.Choice.NEXT&&vis){index++;continue;}
                r.interrupted=true;return r;
            }
        }catch(IOException|RuntimeException e){r.failed=!stop.getAsBoolean();report.append("Interruption : ").append(e.getMessage()).append('\n');}
        finally{q.pulseGate.close();r.interrupted|=stop.getAsBoolean();
            r.detail=reason+" · "+completed+" activation(s) avec retour logique ou déclaré\n"+report+
                "Temps hôte de chaque commande borné ; durée et effet électrique/mécanique réels non certifiés.";}
        return r;
    }
}
