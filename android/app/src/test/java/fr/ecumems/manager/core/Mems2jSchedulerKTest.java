package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.concurrent.atomic.AtomicInteger;
public class Mems2jSchedulerKTest{
    @Test public void mapping(){assertEquals(Mems2jWorkshop.Action.INJECTOR_SEQUENCE,Mems2jSchedulerK.target(0));assertEquals(36,Mems2jSchedulerK.IDS[4]);assertFalse(Mems2jSchedulerK.valid(5));}
    @Test public void onlyTwoObservations(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.SCHEDULER_K,0,4);AtomicInteger n=new AtomicInteger();
        Mems2jWorkshop.Result r=Mems2jSchedulerK.run(q,a->{n.incrementAndGet();Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(a);x.samples=3;x.observationMs=500;x.minMv=12000;x.engineStopped=true;return x;},()->false,p->{},p->{});
        assertEquals(2,n.get());assertTrue(r.schedulerReady);assertFalse(r.attempted);
    }
}
