package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jSensorsTest {
    @Test public void mapUsesProfileAndFullTenSeconds()throws Exception{
        Mems2jSensors.Series s=new Mems2jSensors.Series();for(int i=0;i<=10;i++)s.add(3000,1000L*i);
        assertEquals("Moyenne hors référence",Mems2jSensors.mapVerdict(s,0,10000));
        assertEquals("Moyenne dans la référence",Mems2jSensors.mapVerdict(s,1,10000));
        assertEquals("Observation non concluante",Mems2jSensors.mapVerdict(s,1,14000));
    }
    @Test public void throttleNeedsOpeningReleaseAndOperatorFinish()throws Exception{
        Mems2jSensors.Series s=new Mems2jSensors.Series();s.add(0,0);s.add(8600,200);
        assertEquals("Cycle non observé intégralement",Mems2jSensors.throttleVerdict(s,true,200));
        s.add(0,400);assertEquals("Ouverture dans la référence (≥85°)",Mems2jSensors.throttleVerdict(s,true,400));
        assertEquals("Observation non concluante",Mems2jSensors.throttleVerdict(s,false,400));
    }
    @Test public void crankRawConstructorBitsAreNotDisplaySync(){
        Mems2jSensors.Crank c=new Mems2jSensors.Crank();
        for(int i=0;i<4;i++)c.add(8,150,2);
        assertEquals("CRANKPASSED",c.constructor(true));assertEquals(4,c.synchronizedCount);
        assertEquals("Branche constructeur non concluante",c.constructor(false));
        c.add(16,900,0);c.add(16,900,4);assertEquals("INTFAULT",c.constructor(true));assertTrue(c.loggedTransition);
    }
    @Test public void stoppedReceiptsDoNotProveCrank(){
        Mems2jSensors.Crank c=new Mems2jSensors.Crank();c.add(32,0,7);
        assertEquals("Observation non concluante",c.observation(true));
        c.add(8,0,7);assertEquals("Observation non concluante",c.observation(true));
        c.add(8,0,7);assertTrue(c.observation(true).contains("régime nul"));
    }
    @Test public void faultBitsRemainDistinct(){
        byte[] p=new byte[28];p[0]=0x61;p[1]=0x19;p[13]=4;
        assertFalse(Mems2jSensors.fault(p,true));assertTrue(Mems2jSensors.fault(p,false));
        p[13]=0;p[23]=8;assertTrue(Mems2jSensors.fault(p,true));assertFalse(Mems2jSensors.fault(p,false));
    }
}
