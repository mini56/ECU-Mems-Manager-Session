package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoExtendedSampleTest {
    private static byte[] frame(int size){byte[] b=new byte[size];b[0]=(byte)size;return b;}
    @Test public void sharedReadingsOnUnknownFirmware(){
        byte[] a=frame(28),b=frame(33);
        a[4]=85;a[6]=75;a[9]=50;a[22]=60;a[25]=1;
        b[1]=1;b[2]=80;b[10]=2;b[15]=45;b[19]=(byte)130;b[4]=(byte)147;b[8]=101;b[13]=50;
        RoscoSample older=new RoscoSample(a,b,false,0);
        assertEquals(48,older.values().get("throttle_deg"),0.001);
        assertEquals(30,older.values().get("ambient_c"),0.001);
        assertEquals(1000,older.values().get("throttle_mv"),0.001);
        assertEquals(6,older.values().get("ignition_advance_deg"),0.001);
        assertEquals(50,older.values().get("idle_signed_rpm"),0.001);
        assertEquals(1,older.values().get("closed_loop"),0.001);
        assertFalse(older.values().containsKey("lambda_duty_percent"));
        assertFalse(older.values().containsKey("injection_correction_us"));
    }
    @Test public void oneNineUsesActualTransportNotFirmware(){
        byte[] a=frame(28),b=frame(33);a[15]=8;a[17]=120;a[21]=0;a[27]=0;
        b[1]=8;b[2]=80;b[11]=(byte)130;b[12]=103;b[18]=(byte)48;b[19]=(byte)130;b[20]=(byte)128;b[21]=5;b[23]=1;
        RoscoSample s=new RoscoSample(a,b,true,0);
        assertEquals(40,s.values().get("throttle_deg"),0.001);
        assertEquals(16,s.values().get("injection_correction_us"),0.001);
        assertEquals(3,s.values().get("lambda_feedback_percent"),0.001);
        assertEquals(0,s.values().get("ignition_adjustment_deg"),0.001);
        assertEquals(50,s.values().get("idle_amplitude_rpm"),0.001);
        assertEquals(5,s.values().get("idle_error_rpm"),0.001);
        assertEquals(1,s.values().get("tps_ref1"),0.001);
        assertEquals(1,s.values().get("ignition_on"),0.001);
    }
    @Test public void contradictoryIgnitionAndMissingTailRemainUnknown(){
        byte[] a=frame(28),b=frame(2);a[27]=1;b[1]=8;
        RoscoSample s=new RoscoSample(a,b,true,0);
        assertFalse(s.values().containsKey("ignition_on"));
        assertFalse(s.values().containsKey("ignition_off"));
        assertFalse(s.values().containsKey("tps_ref1"));
        assertTrue(s.values().containsKey("input_80_1B_raw"));
    }
}
