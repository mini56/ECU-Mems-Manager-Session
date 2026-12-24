package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.concurrent.atomic.AtomicInteger;
public class Mems2jCurrentGuidedTest{
    @Test public void batteryFailureStops(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.CURRENT_GUIDED,0,0xa1,1000,-1);
        AtomicInteger n=new AtomicInteger();Mems2jWorkshop.Result r=Mems2jCurrentGuided.run(q,a->{n.incrementAndGet();Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(a);x.samples=3;x.observationMs=500;x.minMv=10999;return x;},()->true,()->false,()->0L,ms->{},x->{},x->{});
        assertEquals(1,n.get());assertFalse(r.attempted);assertFalse(r.readyForMeasuredCurrent());
    }
    @Test public void noActivationWhenCancelled(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.CURRENT_GUIDED,0,0xa1,1000,-1);
        AtomicInteger n=new AtomicInteger();Mems2jWorkshop.Result r=Mems2jCurrentGuided.run(q,a->{n.incrementAndGet();Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(a);x.samples=3;x.observationMs=500;x.minMv=12000;x.engineStopped=true;return x;},()->true,()->false,()->0L,ms->{},p->{Mems2jPulseSequence.Prompt a=q.pulseGate.pending();if(a!=null)q.pulseGate.respond(a.id,Mems2jPulseSequence.Choice.CANCEL);},x->{});
        assertEquals(2,n.get());assertTrue(r.interrupted);assertFalse(r.attempted);
    }
}
