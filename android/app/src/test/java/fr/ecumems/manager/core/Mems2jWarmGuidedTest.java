package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.concurrent.atomic.AtomicLong;
import java.util.ArrayList;
public class Mems2jWarmGuidedTest{
    @Test public void targets(){
        assertFalse(Mems2jWarmGuided.valid(2,4));assertFalse(Mems2jWarmGuided.valid(-1,0));
        assertEquals(1,Mems2jWarmGuided.child(0,2).channel);
        assertEquals(5,Mems2jWarmGuided.child(1,1).channel);
        assertEquals(13,Mems2jWarmGuided.child(2,3).channel);
        assertEquals(Mems2jVehicleReferences.encode(1,2),Mems2jWarmGuided.child(1,Mems2jWarmGuided.withMileage(3,2)).topology);
        assertFalse(Mems2jWarmGuided.valid(2,Mems2jWarmGuided.withMileage(4,1)));
    }
    @Test public void lostSyncStopsBeforeWarm(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.WARM_GUIDED,0,0);
        ArrayList<Mems2jWorkshop.Action> seen=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWarmGuided.run(q,a->{seen.add(a.action);return new Mems2jWorkshop.Result(a);},()->true,()->false,()->0L,ms->{},x->{},x->{});
        assertEquals(1,seen.size());assertFalse(r.guidedChildReceived);
    }
    @Test public void confirmationAndRecheck(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.WARM_GUIDED,1,3);
        ArrayList<Mems2jWorkshop.Action> seen=new ArrayList<>();AtomicLong time=new AtomicLong();
        Mems2jWorkshop.Result r=Mems2jWarmGuided.run(q,a->{seen.add(a.action);Mems2jWorkshop.Result z=new Mems2jWorkshop.Result(a);z.camSynchronized=true;z.warmReached=true;return z;},
            ()->true,()->false,time::get,ms->time.addAndGet(ms),x->{Mems2jPulseSequence.Prompt a=q.pulseGate.pending();if(a!=null)q.pulseGate.respond(a.id,Mems2jPulseSequence.Choice.CONFIRM);},x->{});
        assertEquals(3,seen.size());assertEquals(Mems2jWorkshop.Action.IDLE_STEPPER,seen.get(2));assertTrue(r.guidedChildReceived);
    }
    @Test public void lostConditionsAfterAnswerStops(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.WARM_GUIDED,0,3);
        AtomicLong count=new AtomicLong();
        Mems2jWorkshop.Result r=Mems2jWarmGuided.run(q,a->{count.incrementAndGet();Mems2jWorkshop.Result z=new Mems2jWorkshop.Result(a);z.camSynchronized=true;z.warmReached=true;return z;},
            ()->false,()->false,()->0L,ms->{},x->{Mems2jPulseSequence.Prompt a=q.pulseGate.pending();if(a!=null)q.pulseGate.respond(a.id,Mems2jPulseSequence.Choice.CONFIRM);},x->{});
        assertEquals(2,count.get());assertFalse(r.guidedChildReceived);assertFalse(r.attempted);
    }
}
