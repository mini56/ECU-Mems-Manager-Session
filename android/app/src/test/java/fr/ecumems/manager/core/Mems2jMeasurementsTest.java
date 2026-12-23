package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.LinkedHashMap;
import java.util.Map;
import static org.junit.Assert.*;
public class Mems2jMeasurementsTest {
    @Test public void acquiredAndMainTemperaturesIndependent(){
        Map<String,Double> v=new LinkedHashMap<>();Mems2jMeasurements.decode(0,Hex.bytes(0x61,0,0x0b,0x54,0x0b,0x5e),v);
        assertEquals(16.8,v.get("coolant_c"),1e-8);assertEquals(17.8,v.get("coolant_acquired_c"),1e-8);assertFalse(v.containsKey("oil_c"));
    }
    @Test public void unknownCoilLayoutNeverGuessesAngles(){
        Map<String,Double> v=new LinkedHashMap<>();Mems2jMeasurements.decode(0x0b,Hex.bytes(0x61,0x0b,0,100,0x80,0),v);
        assertEquals(0.2,v.get("coil1_ms"),1e-9);assertEquals(32768,v.get("coil2_raw"),1e-9);assertFalse(v.containsKey("coil2_ms"));assertFalse(v.containsKey("ignition_calculated1_deg"));
    }
    @Test public void injectionSignedLongAndExactLayout(){
        byte[] p=new byte[22];p[0]=0x61;p[1]=0x0c;p[4]=(byte)0xff;p[5]=(byte)0xff;p[6]=(byte)0xfc;p[7]=0x18;p[20]=0x03;p[21]=(byte)0xe8;
        Map<String,Double> v=new LinkedHashMap<>();Mems2jMeasurements.decode(0x0c,p,v);
        assertEquals(-1,v.get("injection_calculated1_ms"),1e-9);assertEquals(1,v.get("injection_deadtime_ms"),1e-9);assertFalse(v.containsKey("injection_calculated5_ms"));
    }
    @Test public void outputAndInputAreRequests(){
        Map<String,Double> v=new LinkedHashMap<>();Mems2jMeasurements.decode(0x15,Hex.bytes(0x61,0x15,2,2),v);
        assertEquals(1,v.get("output_request_fuel_pump"),0);assertEquals(1,v.get("output_request_engine_bay_fan"),0);
        Mems2jMeasurements.decode(0x0f,Hex.bytes(0x61,0x0f,0x22),v);assertEquals(1,v.get("throttle_closed"),0);assertEquals(1,v.get("security_input_high"),0);
    }
    @Test public void pageSpecificRequests(){assertArrayEquals(new int[]{},Mems2jMeasurements.Group.BASIC.requests());assertArrayEquals(new int[]{0x0c,0x0d},Mems2jMeasurements.Group.INJECTION.requests());}
}
