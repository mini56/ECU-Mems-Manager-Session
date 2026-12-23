package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jLinkRestartTest{
    static final class Fake implements Mems2jLinkRestart.Transport{
        long time;int reads,closed,opened;boolean running;
        public byte[] read(byte[] cmd,byte[] expected,int timeout){reads++;return Hex.u(cmd[1])==0x14?Hex.bytes(0x61,0x14,running?16:32):Hex.bytes(0x61,0x09,0,running?1:0);}
        public void suspend(){closed++;}
        public void resume(java.util.function.BooleanSupplier stop){opened++;}
        public void pause(int ms){time+=ms;}
    }
    @Test public void actualNewConfirmationAfterClose(){
        Fake f=new Fake();Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.LINK_RESTART,0,0);
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(q);
        assertFalse(q.restartGate.confirm());
        Mems2jLinkRestart.run(r,f,()->false,()->f.time,s->{if(q.restartGate.pending()){assertEquals(1,f.closed);assertTrue(q.restartGate.confirm());assertFalse(q.restartGate.confirm());}});
        assertEquals(1,f.opened);assertFalse(r.uncertain());assertEquals(2,f.reads);
    }
    @Test public void noConfirmationNoReopen(){
        Fake f=new Fake();Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.LINK_RESTART,0,0));
        Mems2jLinkRestart.run(r,f,()->false,()->f.time,s->{});
        assertEquals(1,f.closed);assertEquals(0,f.opened);assertTrue(r.uncertain());
    }
    @Test public void runningEngineNeverSuspends(){
        Fake f=new Fake();f.running=true;Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.LINK_RESTART,0,0));
        Mems2jLinkRestart.run(r,f,()->false,()->f.time,s->{});
        assertEquals(0,f.closed);assertEquals(0,f.opened);
    }
}
