package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.*;
import static org.junit.Assert.*;
public class Mems2jLearnedSettingsTest {
    private static byte[] faults(){byte[] p=new byte[28];p[0]=0x61;p[1]=0x19;return p;}
    private static byte[] settings(){return Hex.bytes(0x61,0x3a,0,0,0,0,0,0);}
    @Test public void resetOneCommandAndIndependentReadback(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jLearnedSettings.Result r=Mems2jLearnedSettings.run(Mems2jLearnedSettings.Action.RESET,(cmd,expected,timeout,pending)->{
            sent.add(cmd);if(Hex.u(cmd[1])==0x18)return Hex.bytes(0x61,0x18,2);
            if(Hex.u(cmd[1])==0x19)return faults();if(Hex.u(cmd[1])==0x3a)return settings();return expected;
        },()->false);
        assertEquals(4,sent.size());assertArrayEquals(Hex.bytes(0x31,0xc9),sent.get(1));assertTrue(r.complete());assertFalse(r.uncertain());
    }
    @Test public void noSuccessFromAckAlone(){
        Mems2jLearnedSettings.Result r=Mems2jLearnedSettings.run(Mems2jLearnedSettings.Action.RESET,(cmd,expected,timeout,pending)->{
            if(Hex.u(cmd[1])==0x18)return Hex.bytes(0x61,0x18,2);if(Hex.u(cmd[1])==0x19)return null;return expected;
        },()->false);
        assertTrue(r.acknowledged);assertFalse(r.complete());assertTrue(r.uncertain());
    }
    @Test public void sessionLevelNotAuthorizationGate(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jLearnedSettings.Result r=Mems2jLearnedSettings.run(Mems2jLearnedSettings.Action.RESET,(cmd,expected,timeout,pending)->{
            sent.add(cmd);if(Hex.u(cmd[1])==0x18)return Hex.bytes(0x7f,0x21,0x12);return Hex.bytes(0x7f,0x31,0x22);
        },()->false);
        assertEquals(2,sent.size());assertTrue(r.attempted);assertFalse(r.acknowledged);assertFalse(r.uncertain());
    }
    @Test public void requireExactlyKnownAdaptationShape(){
        assertFalse(Mems2jLearnedSettings.defaults(Hex.bytes(0x61,0x3a,0,0)));
        assertTrue(Mems2jLearnedSettings.defaults(settings()));
        assertFalse(Mems2jLearnedSettings.defaults(Hex.bytes(0x61,0x3a,0,0,0,0,0,0,0,1)));
    }
}
