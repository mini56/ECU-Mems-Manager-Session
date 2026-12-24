package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.Collections;
import static org.junit.Assert.*;
public class EngineInstrumentTest {
    @Test public void actualZeroAndMissingAreDifferent(){
        assertFalse(EngineInstrument.RPM.reading(Collections.emptyMap()).present);
        EngineInstrument.Reading zero=EngineInstrument.RPM.reading(Collections.singletonMap("rpm",0.0));
        assertTrue(zero.present);assertEquals(0,zero.value,0);assertEquals(0,zero.fraction,0);
    }
    @Test public void scaleNeverChangesNumericalMeasurement(){
        EngineInstrument.Reading reading=EngineInstrument.RPM.reading(Collections.singletonMap("rpm",9000.0));
        assertTrue(reading.outsideDisplayRange);assertEquals(9000,reading.value,0);assertEquals(1,reading.fraction,0);
        assertFalse(EngineInstrument.COOLANT.reading(Collections.singletonMap("coolant_c",Double.NaN)).present);
        assertEquals(.5,EngineInstrument.BATTERY.reading(Collections.singletonMap("battery_v",10.0)).fraction,0);
    }
}
