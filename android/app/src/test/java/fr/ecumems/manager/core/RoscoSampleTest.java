package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoSampleTest {
    @Test public void decodesPartialWithoutFirmware() {
        RoscoSample s = new RoscoSample(Hex.bytes(9,0x04,0xB0,85,255,75,0,45,128),null,true,42);
        assertEquals(1200.0,s.values().get("rpm"),0.0);
        assertEquals(30.0,s.values().get("coolant_c"),0.0);
        assertEquals(12.8,s.values().get("battery_v"),0.01);
        assertFalse(s.values().containsKey("lambda_mv"));
        assertTrue(s.dtcBytes().isEmpty());
    }
    @Test public void missingTemperatureNeverBecomesValue() {
        RoscoSample s = new RoscoSample(Hex.bytes(6,0,0,255,0,0),null,true,42);
        assertFalse(s.values().containsKey("coolant_c"));
        assertFalse(s.values().containsKey("intake_c"));
        assertEquals(255.0,s.values().get("coolant_raw"),0.0);
        assertEquals(0.0,s.values().get("rpm"),0.0);
    }
    @Test(expected=IllegalArgumentException.class) public void rejectsTruncatedFrame() {
        new RoscoSample(Hex.bytes(10,0,0),null,true,42);
    }
}
