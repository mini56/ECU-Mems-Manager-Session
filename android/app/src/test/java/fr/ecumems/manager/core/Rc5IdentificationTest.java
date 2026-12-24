package fr.ecumems.manager.core;

import org.junit.Test;
import static org.junit.Assert.*;

public class Rc5IdentificationTest {
    private static byte[] packet(int... payload){
        byte[] p=new byte[payload.length+3];p[0]=(byte)(0xc0|(p.length-1));p[1]=(byte)0xee;
        int sum=Hex.u(p[0])+Hex.u(p[1]);for(int i=0;i<payload.length;i++){p[i+2]=(byte)payload[i];sum+=Hex.u(p[i+2]);}
        p[p.length-1]=(byte)(0xff-sum);return p;
    }
    @Test public void fullRc5IdentificationMatchesDesktop(){
        Rc5Identification result=Rc5Identification.decode(packet(0,0,0,0,0,0,0,0x23,0xe9,0x12,0x34,0xab,0xcd,0,0));
        assertEquals(2,result.variant);assertEquals("RC5",result.type());assertEquals(15,result.payloadLength);
        assertEquals("1234ABCD",result.barcode);assertEquals(Integer.valueOf(0xe9),result.configuration);assertEquals(Integer.valueOf(9),result.circuitMask);
        assertFalse(result.describe().contains("partielle"));
    }
    @Test public void legacyEc5AndPartialBarcode(){
        Rc5Identification result=Rc5Identification.decode(packet(0,0,0,0,0,0,0,0x12,1,1,2,3));
        assertEquals("EC5",result.type());assertNull(result.barcode);assertEquals(Integer.valueOf(0x19),result.circuitMask);
        assertTrue(result.describe().contains("12/15"));
    }
    @Test public void missingFieldsAreNotZero(){
        Rc5Identification result=Rc5Identification.decode(packet(0,0));
        assertEquals(0,result.variant);assertNull(result.configuration);assertNull(result.circuitMask);assertNull(result.barcode);
    }
    @Test public void alternateLegacyConfigurationMatchesPc(){
        Rc5Identification result=Rc5Identification.decode(packet(0,0,0,0,0,0,0,0,2));
        assertEquals(0,result.variant);assertEquals(Integer.valueOf(31),result.circuitMask);
    }
    @Test(expected=IllegalArgumentException.class) public void rejectsChecksumError(){
        byte[] p=packet(0,0);p[p.length-1]^=1;Rc5Identification.decode(p);
    }
    @Test(expected=IllegalArgumentException.class) public void rejectsRequestEcho(){
        Rc5Identification.decode(Rc5Session.request(0xee));
    }
}
