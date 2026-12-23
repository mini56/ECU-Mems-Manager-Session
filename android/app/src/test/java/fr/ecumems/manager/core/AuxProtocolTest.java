package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class AuxProtocolTest{
    @Test public void rc5ChecksumsAndExpectedHeaders(){
        assertArrayEquals(Hex.bytes(0x82,0xee,0x8f),Rc5Session.request(0xee));
        assertTrue(Rc5Session.valid(Hex.bytes(0xc2,0,0x3d)));
        assertFalse(Rc5Session.valid(Hex.bytes(0xc2,0,0x3e)));
        assertEquals(-1,Rc5Session.packetLength(0x55));
    }
    @Test public void lucasLengthAndEcho(){
        assertArrayEquals(Hex.bytes(3,0x80,0),Lucas5AsSession.extractStatus(Hex.bytes(0,0x83,3,0x80,0),false));
        assertNull(Lucas5AsSession.extractStatus(Hex.bytes(0x83,0x32,0,0,2,1),true));
        byte[] longPacket=new byte[131];longPacket[0]=(byte)0x83;
        assertNull(Lucas5AsSession.extractStatus(longPacket,false));
        assertArrayEquals(longPacket,Lucas5AsSession.extractStatus(longPacket,true));
    }
}
