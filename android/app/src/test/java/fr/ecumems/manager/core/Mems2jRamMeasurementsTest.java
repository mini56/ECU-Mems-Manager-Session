package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.Map;
import java.util.List;
import static org.junit.Assert.*;
public class Mems2jRamMeasurementsTest{
    @Test public void allNineLayoutsHaveQualifiedWindows(){
        for(String rom:Mems2jRamMeasurements.ROMS){
            List<Mems2jRamMeasurements.Window> w=Mems2jRamMeasurements.windows(rom,Mems2jMeasurements.Group.RAM_POWERTRAIN);
            assertEquals(5,w.size());for(Mems2jRamMeasurements.Window window:w)assertTrue(window.count>=1&&window.count<=34);
        }
        assertTrue(Mems2jRamMeasurements.windows("UNKNOWN",Mems2jMeasurements.Group.RAM_POWERTRAIN).isEmpty());
    }
    @Test public void signed32AndCorrectBankLayout(){
        Mems2jRamMeasurements.Window w=Mems2jRamMeasurements.windows("KSJ3P010",Mems2jMeasurements.Group.RAM_POWERTRAIN).get(0);
        assertArrayEquals(Hex.bytes(0x23,0,2,0x98,16),w.request());
        byte[] p=new byte[17];p[0]=0x63;p[1]=(byte)255;p[2]=(byte)255;p[3]=(byte)255;p[4]=(byte)156;
        Map<String,Double> decoded=w.decode(p);assertEquals(-0.1,decoded.get("injection_corrected1_ms"),0.00001);
        assertFalse(decoded.containsKey("injection_corrected2_ms"));assertNull(w.decode(new byte[16]));
        assertEquals(32,Mems2jRamMeasurements.windows("KMJ7V001",Mems2jMeasurements.Group.RAM_POWERTRAIN).get(0).count);
    }
}
