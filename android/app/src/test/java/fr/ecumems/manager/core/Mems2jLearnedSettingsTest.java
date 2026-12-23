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
    @Test public void individualStepSignedAndVerified(){
        List<byte[]> sent=new ArrayList<>();
        byte[] before=Hex.bytes(0x61,0x3a,0xff,0xff,0,0,0,0),after=settings();
        Mems2jLearnedSettings.Result r=Mems2jLearnedSettings.run(Mems2jLearnedSettings.Action.ADVANCE_UP,(cmd,expected,timeout,pending)->{
            sent.add(cmd);return sent.size()==1?before:sent.size()==2?expected:after;
        },()->false);
        assertArrayEquals(Hex.bytes(0x31,0xc5,0,0),sent.get(1));assertTrue(r.complete());
    }
    @Test public void dualBankIndividualFuelIsNotSent(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jLearnedSettings.Result r=Mems2jLearnedSettings.run(Mems2jLearnedSettings.Action.RICHER,(cmd,expected,timeout,pending)->{
            sent.add(cmd);return Hex.bytes(0x61,0x3a,0,0,0,0,0,0,0,0);
        },()->false);
        assertEquals(1,sent.size());assertFalse(r.attempted);assertFalse(r.complete());
    }
    @Test public void resetOnlyNonzeroCorrectionsAndBothBanks(){
        List<byte[]> calls=new ArrayList<>();
        byte[] initial=Hex.bytes(0x61,0x3a,0,0,0,0,0,0,0,1);
        byte[] after=Hex.bytes(0x61,0x3a,0,0,0,0,0,0,0,0);
        Mems2jLearnedSettings.Result r=Mems2jLearnedSettings.run(Mems2jLearnedSettings.Action.RESET_CORRECTIONS,(cmd,expected,timeout,pending)->{
            calls.add(cmd);return calls.size()==1?initial:calls.size()==2?expected:after;
        },()->false);
        assertArrayEquals(Hex.bytes(0x31,0xdb,0,0),calls.get(1));assertTrue(r.complete());
    }
    @Test public void saveDoesNotCertifyPersistence(){
        byte[] before=Hex.bytes(0x61,0x3a,0,1,0,2,0,3);
        List<byte[]> calls=new ArrayList<>();
        Mems2jLearnedSettings.Result r=Mems2jLearnedSettings.run(Mems2jLearnedSettings.Action.SAVE,(cmd,expected,timeout,pending)->{calls.add(cmd);return calls.size()==2?expected:before;},()->false);
        assertArrayEquals(Hex.bytes(0x31,0xc5,0,1),calls.get(1));assertTrue(r.complete());assertTrue(r.description().contains("Aucune preuve de persistance"));
    }
    @Test public void requireExactlyKnownAdaptationShape(){
        assertFalse(Mems2jLearnedSettings.defaults(Hex.bytes(0x61,0x3a,0,0)));
        assertTrue(Mems2jLearnedSettings.defaults(settings()));
        assertFalse(Mems2jLearnedSettings.defaults(Hex.bytes(0x61,0x3a,0,0,0,0,0,0,0,1)));
    }
}
