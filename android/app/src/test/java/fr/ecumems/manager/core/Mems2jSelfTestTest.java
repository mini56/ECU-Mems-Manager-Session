package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.*;
import static org.junit.Assert.*;
public class Mems2jSelfTestTest {
    @Test public void exactConstructorCodes(){
        assertEquals("TESTPASSED",Mems2jSelfTest.code(0));assertEquals("ROMFAULT",Mems2jSelfTest.code(1));
        assertEquals("ADCFAULT",Mems2jSelfTest.code(4));assertEquals("BOTHFAULTS",Mems2jSelfTest.code(5));
        assertEquals("DISPFAULT",Mems2jSelfTest.code(7));assertFalse(Mems2jSelfTest.known(7));
    }
    @Test public void decodeOnlyTwoFlagsInSameWindow(){
        for(String rom:Mems2jRamMeasurements.ROMS){
            Mems2jRamMeasurements.Window w=Mems2jSelfTest.window(rom);
            assertNotNull(w);assertEquals(21,w.count);assertEquals(2,w.fields.length);
            byte[] p=new byte[w.count+1];p[0]=0x63;
            Map<String,Double> decoded=w.decode(p);
            Mems2jSelfTest.Snapshot s=Mems2jSelfTest.snapshot(rom,1,100,decoded);
            assertNotNull(s);assertTrue(s.fresh(rom,3100));assertFalse(s.fresh(rom,3101));
            assertNull(w.decode(new byte[2]));
        }
        assertNull(Mems2jSelfTest.window("UNKNOWN"));
    }
    @Test public void comparisonNeedsNewerSameRomObservation(){
        Map<String,Double> a=new HashMap<>();a.put(Mems2jSelfTest.RAM,0.0);a.put(Mems2jSelfTest.GUARD,1.0);
        Mems2jSelfTest.Snapshot one=Mems2jSelfTest.snapshot("ADJMP002",1,100,a);
        Mems2jSelfTest.Snapshot two=Mems2jSelfTest.snapshot("ADJMP002",2,101,a);
        assertEquals("indicateurs inchangés",Mems2jSelfTest.compare(one,two));
        assertEquals("comparaison indisponible",Mems2jSelfTest.compare(two,one));
        a.put(Mems2jSelfTest.RAM,1.0);assertEquals("variation observée",Mems2jSelfTest.compare(one,Mems2jSelfTest.snapshot("ADJMP002",2,102,a)));
        assertEquals("comparaison indisponible",Mems2jSelfTest.compare(one,Mems2jSelfTest.snapshot("ADJMP003",2,102,a)));
    }
}
