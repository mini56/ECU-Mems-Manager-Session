package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoContactCycleTest {
    private static RoscoSample frame(int trim){byte[] a=new byte[28],b=new byte[12];a[0]=28;b[0]=12;b[1]=1;b[11]=(byte)trim;return new RoscoSample(a,b,false,0);}
    private static RoscoContactCycle before(){RoscoContactCycle c=new RoscoContactCycle();c.connected(0,12,"port","12 34 56 78",100);c.receipt(frame(123),200);assertTrue(c.start(210));c.receipt(frame(123),300);c.receipt(frame(123),550);c.receipt(frame(123),800);return c;}
    @Test public void twoSeparateSessionsRequireLossAndPhysicalConfirmation(){
        RoscoContactCycle c=before();assertEquals(RoscoContactCycle.Phase.AWAIT_LOSS,c.phase());assertFalse(c.confirmOff(810));
        c.closed(true,900);assertEquals(RoscoContactCycle.Phase.AWAIT_OFF,c.phase());assertTrue(c.confirmOff(1000));
        c.connected(0,12,"port","12 34 56 78",1100);
        c.receipt(frame(123),1200);c.receipt(frame(123),1450);c.receipt(frame(123),1700);
        assertEquals(RoscoContactCycle.Phase.COMPLETE,c.phase());assertTrue(c.status().contains("Inchangée"));assertTrue(c.status().contains("Aucun autotest"));
    }
    @Test public void mismatchManualCloseAndTimeoutNeverComplete(){
        RoscoContactCycle c=before();c.closed(false,900);assertEquals(RoscoContactCycle.Phase.FAILED,c.phase());
        c=before();c.closed(true,900);c.confirmOff(1000);c.connected(0,12,"port","99",1100);assertEquals(RoscoContactCycle.Phase.FAILED,c.phase());
        c=before();c.closed(true,900);assertTrue(c.expire(60210));assertEquals(RoscoContactCycle.Phase.FAILED,c.phase());
    }
    @Test public void changedAndVariableTrimAreObservations(){
        RoscoContactCycle c=before();c.closed(true,900);c.confirmOff(1000);c.connected(0,12,"port","12 34 56 78",1100);
        c.receipt(frame(124),1200);c.receipt(frame(124),1450);c.receipt(frame(124),1700);assertTrue(c.status().contains("Modifiée"));
        c=before();c.closed(true,900);c.confirmOff(1000);c.connected(0,12,"port","12 34 56 78",1100);
        c.receipt(frame(124),1200);c.receipt(frame(125),1450);c.receipt(frame(124),1700);assertTrue(c.status().contains("Variable"));
    }
}
