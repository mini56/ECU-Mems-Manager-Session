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
    @Test public void strategyWindowsAreBoundedForEveryRom(){
        for(String rom:Mems2jRamMeasurements.ROMS){
            List<Mems2jRamMeasurements.Window> w=Mems2jRamMeasurements.windows(rom,Mems2jMeasurements.Group.RAM_STRATEGIES);
            assertEquals(5,w.size());assertEquals(21,w.get(0).count);assertEquals(13,w.get(2).count);
            byte[] p=new byte[9];p[0]=0x63;java.util.Arrays.fill(p,1,5,(byte)255);
            assertEquals(4294967295.0,w.get(4).decode(p).get("cpu32_stack_word0_raw"),0.0);
        }
        Mems2jRamMeasurements.Window b=Mems2jRamMeasurements.windows("KSJ3P010",Mems2jMeasurements.Group.RAM_STRATEGIES).get(0);
        byte[] p=new byte[22];p[0]=0x63;p[1]=4;
        assertEquals(1.0,b.decode(p).get("intake_air_backup_active"),0.0);
        assertFalse(b.decode(p).containsKey("engine_failed_start"));
    }
    @Test public void lambdaAndIdleWindowsRespectBankAndKnownBits(){
        for(String rom:Mems2jRamMeasurements.ROMS){
            List<Mems2jRamMeasurements.Window> w=Mems2jRamMeasurements.windows(rom,Mems2jMeasurements.Group.RAM_IDLE);
            assertEquals(5,w.size());assertEquals(24,w.get(2).count);
        }
        List<Mems2jRamMeasurements.Window> w=Mems2jRamMeasurements.windows("KSJ3P010",Mems2jMeasurements.Group.RAM_IDLE);
        byte[] p=new byte[15];p[0]=0x63;p[1]=1;p[3]=1;p[4]=1;
        Map<String,Double> values=w.get(0).decode(p);
        assertEquals(1.0,values.get("lambda_fault1_present"),0.0);
        assertEquals(1.0,values.get("lambda_fault1_logged"),0.0);
        assertFalse(values.containsKey("lambda_fitted1"));assertFalse(values.containsKey("lambda_fault2_present"));
        w=Mems2jRamMeasurements.windows("KMJ7P003",Mems2jMeasurements.Group.RAM_IDLE);
        p[1]=2;p[3]=2;assertEquals(1.0,w.get(0).decode(p).get("lambda_fitted2"),0.0);
        byte[] position=new byte[4];position[0]=0x63;position[2]=3;
        assertEquals(1.5,w.get(4).decode(position).get("idle_learned_base_steps"),0.0);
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
