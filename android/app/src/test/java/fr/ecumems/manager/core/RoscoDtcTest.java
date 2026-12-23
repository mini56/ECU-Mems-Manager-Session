package fr.ecumems.manager.core;

import org.junit.Test;
import static org.junit.Assert.*;

public class RoscoDtcTest {
    @Test public void ordinaryBitsOnly(){
        RoscoDtc.Group g=RoscoDtc.decode(1,0xA6);
        assertEquals(0xA2,g.faultBits);
        assertEquals(4,g.unknownBits);
        assertEquals(3,g.faults.size());
        assertFalse(g.verified);
    }
    @Test public void zeroAndMissingAreDistinct(){
        assertTrue(RoscoDtc.decode(0,0).verified);
        assertTrue(RoscoDtc.decode(0,null).missing);
        assertTrue(RoscoDtc.decode(2,0).verified); // actual zero octet has no asserted bit (memsextendeddtc.h)
    }
    @Test public void noFirmwareSpecificGuess(){
        RoscoDtc.Group g=RoscoDtc.decode(4,0xff);
        assertEquals(0,g.faultBits);
        assertEquals(0xff,g.unknownBits);
        assertFalse(g.verified);
    }
}
