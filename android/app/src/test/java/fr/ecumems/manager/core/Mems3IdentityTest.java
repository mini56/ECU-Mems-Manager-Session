package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems3IdentityTest {
    @Test public void actualVinLayout(){
        byte[] response=Hex.bytes(0x5a,0x87,'S','A','X','X','X','X','X','X','X','X','X',0x12,0x3a,0xff);
        assertEquals("SAXXXXXXXXX123AFF",Mems3Identity.vin(response));
        response[4]='a';assertNull(Mems3Identity.vin(response));assertNull(Mems3Identity.vin(Hex.bytes(0x5a,0x87)));
    }
    @Test public void distinctCoilsAndPartial(){
        KwpSample full=new KwpSample(true);full.receipt(Hex.bytes(0x21,0x0b),Hex.bytes(0x61,0x0b,0x00,0x64,0x12,0x34));
        assertEquals(100.0,full.values().get("coil1_us"),0);assertEquals(4660.0,full.values().get("coil2_us"),0);
        KwpSample partial=new KwpSample(true);partial.receipt(Hex.bytes(0x21,0x0b),Hex.bytes(0x61,0x0b,0,1));
        assertFalse(partial.values().containsKey("coil2_us"));
    }
}
