package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class KwpCodecTest {
    @Test public void actual2jReadEnvelope(){
        assertArrayEquals(Hex.bytes(2,0x21,9,0x2c),KwpCodec.encode(Hex.bytes(0x21,9),false));
        assertArrayEquals(Hex.bytes(0xc1,0xd5,0x8f),KwpCodec.decode(Hex.bytes(3,0xc1,0xd5,0x8f,0x28),false));
        assertNull(KwpCodec.decode(Hex.bytes(3,0xc1,0xd5,0x8f,0x29),false));
    }
    @Test public void actual3WakeEnvelope(){
        assertArrayEquals(Hex.bytes(0xb8,0x13,0xf7,2,0x1a,0x9a,0xde),KwpCodec.encode(Hex.bytes(0x1a,0x9a),true));
        assertArrayEquals(Hex.bytes(0x5a,0x9a),KwpCodec.decode(Hex.bytes(0,0,0,2,0x5a,0x9a,0xc2),true));
        assertNull(KwpCodec.decode(Hex.bytes(0,0,0,2,0x5a,0x9a,0xc3),true));
    }
    @Test public void truncatedAndUnknownVariant(){
        KwpSample s=new KwpSample(false);
        s.receipt(Hex.bytes(0x21,0x06),Hex.bytes(0x61,0x06,0x11,0x94));
        assertEquals(45.0,s.values().get("map_kpa"),0.001);
        assertFalse(s.values().containsKey("rpm"));
        s.receipt(Hex.bytes(0x21,0x09),Hex.bytes(0x7f,0x21,0x12));
        assertFalse(s.values().containsKey("rpm"));
        assertTrue(s.evidence().contains("7F 21 12"));
    }
}
