package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jIacTest {
    @Test public void calibrationBoundaries(){
        assertEquals(0x100026,Mems2jIac.calibrationAddress(0x100000,0x26));
        assertEquals(-1,Mems2jIac.calibrationAddress(0x100001,0x26));
        assertEquals(-1,Mems2jIac.calibrationAddress(0x11fff0,0x26));
        assertArrayEquals(Hex.bytes(0x23,0x10,0,0x26,2),Mems2jIac.ramRequest(0x100026,2));
    }
    @Test public void unknownMapDoesNotInventAddresses(){assertNull(Mems2jIac.layout("UNKNOWN"));}
    @Test public void controlStateUsesIndependentBits(){
        Mems2jIac.Layout l=Mems2jIac.layout("KSJ3P010");
        byte[] p=new byte[l.maskAddress+4-l.flags+1];p[0]=0x63;
        assertTrue(Mems2jIac.decodeState(l,p).normal());
        p[1+l.forceOffset]=0x20;p[1+l.maskAddress-l.flags+1]=4;
        assertTrue(Mems2jIac.decodeState(l,p).exclusive());
        p[2+l.forceOffset]=0x40;assertFalse(Mems2jIac.decodeState(l,p).exclusive());
    }
}
