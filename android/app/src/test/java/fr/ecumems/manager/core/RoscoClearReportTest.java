package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoClearReportTest {
    private static RoscoSample sample(int aFault,int bFault,boolean tail){
        byte[] a=new byte[15];a[0]=15;a[13]=(byte)aFault;a[14]=(byte)bFault;
        byte[] b=tail?new byte[23]:null;if(b!=null)b[0]=(byte)b.length;
        return new RoscoSample(a,b,true,0);
    }
    @Test public void actualReadbackDistinguishesDisappearedAndRemaining(){
        RoscoClearReport r=RoscoClearReport.compare(sample(3,2,true),sample(1,2,true));
        assertEquals(6,r.groupsReceived);assertEquals(1,r.disappeared);assertEquals(2,r.remaining);
        assertTrue(r.afterAvailable);
    }
    @Test public void partialReadbackDoesNotProveOtherGroupsCleared(){
        RoscoClearReport r=RoscoClearReport.compare(sample(1,0,true),sample(0,0,false));
        assertEquals(2,r.groupsReceived);assertEquals(4,r.groupsUnqualified);assertEquals(1,r.disappeared);
        assertFalse(RoscoClearReport.compare(sample(1,0,true),null).afterAvailable);
    }
}
