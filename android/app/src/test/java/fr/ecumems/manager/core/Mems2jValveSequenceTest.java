package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jValveSequenceTest{
    @Test public void commands(){assertEquals(Mems2jWorkshop.Action.VIS2,Mems2jValveSequence.child(Mems2jWorkshop.Action.VIS_ACOUSTIC,2).action);assertEquals(5000,Mems2jValveSequence.child(Mems2jWorkshop.Action.PURGE_ACOUSTIC,5).channel);}
    @Test public void fiveCyclesOnly(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.PURGE_ACOUSTIC,0,0);int[] n={0};
        Mems2jWorkshop.Result r=Mems2jValveSequence.run(q,a->{n[0]++;Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(a);Mems2jTimedOutput.Result t=new Mems2jTimedOutput.Result();t.attempted=true;t.acknowledged=true;t.releaseAck=true;t.beforeRelease=Mems2jTimedOutput.State.PARAMETER;t.afterRelease=Mems2jTimedOutput.State.NORMAL;x.timedResult=t;return x;},
            ()->true,()->false,()->0L,ms->{},s->{Mems2jPulseSequence.Prompt a=q.pulseGate.pending();if(a!=null)q.pulseGate.respond(a.id,a.stage==Mems2jPulseSequence.Stage.CONFIRM?Mems2jPulseSequence.Choice.CONFIRM:a.stage==Mems2jPulseSequence.Stage.AUDIBLE?Mems2jPulseSequence.Choice.NOT_HEARD:Mems2jPulseSequence.Choice.FINISH);},s->{});
        assertEquals(5,n[0]);assertTrue(r.valveLastPost);assertFalse(r.uncertain());
    }
    @Test public void ambiguityStops(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.PURGE_ACOUSTIC,0,0);int[] n={0};
        Mems2jWorkshop.Result r=Mems2jValveSequence.run(q,a->{n[0]++;Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(a);Mems2jTimedOutput.Result t=new Mems2jTimedOutput.Result();t.attempted=true;t.acknowledged=true;t.releaseAck=false;x.timedResult=t;return x;},()->true,()->false,()->0L,ms->{},s->{Mems2jPulseSequence.Prompt a=q.pulseGate.pending();if(a!=null)q.pulseGate.respond(a.id,Mems2jPulseSequence.Choice.CONFIRM);},s->{});
        assertEquals(1,n[0]);assertTrue(r.uncertain());
    }
}
