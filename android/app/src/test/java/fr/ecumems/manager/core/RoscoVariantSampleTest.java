package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoVariantSampleTest {
    private static byte[] frame(int size){byte[] b=new byte[size];b[0]=(byte)size;return b;}
    @Test public void actualNaProfileUsesItsScalesAndPolarity(){
        byte[] a=frame(28),b=frame(33);
        a[4]=85;a[6]=75;a[9]=(byte)255;a[11]=0;a[15]=8;a[17]=120;a[27]=0;
        b[1]=0x10;b[2]=80;b[11]=(byte)130;b[12]=103;b[19]=(byte)130;b[23]=1;
        RoscoSample s=new RoscoSample(a,b,false,0,"EKDMF005",Hex.bytes(0x90,0,5,0));
        assertNotNull(s.profile);
        assertEquals(40,s.values().get("throttle_deg"),0.001);
        assertEquals(5000,s.values().get("throttle_mv"),0.001);
        assertEquals(16,s.values().get("injection_correction_us"),0.001);
        assertEquals(3,s.values().get("lambda_feedback_percent"),0.001);
        assertEquals(50,s.values().get("idle_amplitude_rpm"),0.001);
        assertEquals(1,s.values().get("pn_active"),0.001);
        assertEquals(1,s.values().get("ignition_on"),0.001);
        assertEquals(20,s.values().get("fuel_temp_c"),0.001);
        assertFalse(s.values().containsKey("ambient_c"));
    }
    @Test public void distinctNaLambdaLayoutAndUnknownProfile(){
        byte[] a=frame(28),b=frame(33);a[9]=50;b[2]=80;b[11]=(byte)130;b[12]=103;
        RoscoSample alternate=new RoscoSample(a,b,false,0,"EKDMF002",Hex.bytes(0x90,0,2,0));
        assertNotNull(alternate.profile);
        assertEquals(16,alternate.values().get("injection_correction_us"),0.001);
        assertFalse(alternate.values().containsKey("lambda_feedback_percent"));
        assertEquals(103,alternate.values().get("lambda_correction_raw"),0.001);
        RoscoSample unknown=new RoscoSample(a,b,false,0,"UNKNOWN1",Hex.bytes(0x90,0,2,0));
        assertEquals(48,unknown.values().get("throttle_deg"),0.001);
        assertEquals(1000,unknown.values().get("throttle_mv"),0.001);
        assertFalse(unknown.values().containsKey("injection_correction_us"));
    }
    @Test public void nineteenConstantAndFanMeaningUseVerifiedName(){
        byte[] a=frame(28),b=frame(33);a[4]=85;a[6]=75;b[32]=8;
        RoscoSample s=new RoscoSample(a,b,true,0,"KBHBG009",Hex.bytes(0x90,0,9,0));
        assertFalse(s.values().containsKey("ambient_c"));
        assertFalse(s.values().containsKey("fuel_temp_c"));
        assertEquals(85,s.values().get("ambient_raw"),0.001);
        assertEquals(1,s.values().get("fan_request"),0.001);
        RoscoSample unknown=new RoscoSample(a,b,true,0,"UNKNOWN1",Hex.bytes(0x90,0,9,0));
        assertEquals(30,unknown.values().get("ambient_c"),0.001);
        assertFalse(unknown.values().containsKey("fan_request"));
    }
}
