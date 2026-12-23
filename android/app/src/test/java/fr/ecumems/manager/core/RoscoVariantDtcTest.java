package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoVariantDtcTest {
    @Test public void actualNameAndD0QualifyNaOnly(){
        byte[] id=Hex.bytes(0x90,0,5,0);
        RoscoProfile p=RoscoProfile.select(false,"EKDMF005",id);
        assertNotNull(p);assertTrue(p.fuelTemperature);
        assertEquals(0x20,RoscoDtc.decode(0,0x20,p,p.name).faultBits);
        assertEquals(0x14,RoscoDtc.decode(2,0x54,p,p.name).faultBits);
        assertEquals(0x40,RoscoDtc.decode(2,0x54,p,p.name).stateBits);
        assertTrue(RoscoDtc.decode(3,255,p,p.name).notUsed);
        assertNull(RoscoProfile.select(true,"EKDMF005",id));
        assertNull(RoscoProfile.select(false,"EKDMF005",Hex.bytes(0x90,0,6,0)));
        assertNull(RoscoProfile.select(false,"UNKNOWN1",id));
    }
    @Test public void nineteenExtendedDefectAndStateAreDistinct(){
        RoscoDtc.Group g=RoscoDtc.decode(3,5,null,"KBHBG009");
        assertEquals(1,g.faultBits);assertEquals(4,g.stateBits);
        assertEquals(1,g.faults.size());assertEquals(1,g.states.size());
        assertTrue(RoscoDtc.decode(4,0,null,"KBHBG009").notUsed);
        assertEquals(0x06,RoscoDtc.decode(5,6,null,"KBHBG009").faultBits);
        assertEquals(0x04,RoscoDtc.decode(0,4,null,"KBHBG009").faultBits);
    }
    @Test public void unknownAndReservedBytesNeverBecomeFaults(){
        RoscoDtc.Group g=RoscoDtc.decode(4,255,null,"UNKNOWN1");
        assertEquals(0,g.faultBits);assertEquals(255,g.unknownBits);
        assertTrue(RoscoDtc.decode(5,255,null,"TBP7F015").notUsed);
        assertFalse(RoscoDtc.decode(5,1,null,"TBP7F015").notUsed);
        assertEquals(0,RoscoDtc.decode(3,4,null,"KBHBG009").faultBits);
    }
}
