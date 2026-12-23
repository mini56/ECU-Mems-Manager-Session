package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.*;
import static org.junit.Assert.*;
public class Mems2jFaultClearTest {
    static byte[] faults(){byte[] p=new byte[28];p[0]=0x61;p[1]=0x19;return p;}
    @Test public void exactHistoricalOffsetsNotPresentOrVariant(){
        byte[] p=faults();p[10]=1;p[26]=1;assertEquals(Mems2jFaultClear.Readback.CLEARED,Mems2jFaultClear.readback(p));
        p[27]=1;assertEquals(Mems2jFaultClear.Readback.REMAIN,Mems2jFaultClear.readback(p));
        assertEquals(Mems2jFaultClear.Readback.UNAVAILABLE,Mems2jFaultClear.readback(Arrays.copyOf(p,27)));
    }
    @Test public void renewalAndOneClearThenRead(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jFaultClear.Result r=Mems2jFaultClear.run(faults(),(cmd,expected,timeout,pending)->{
            sent.add(cmd);if(cmd[0]==0x27)return Hex.bytes(0x67,1,0,0);
            if(cmd[0]==0x21)return faults();return expected;
        },()->false);
        assertEquals(4,sent.size());assertEquals(17,sent.get(2).length);assertEquals(0xcb,Hex.u(sent.get(2)[1]));for(int i=2;i<17;i++)assertEquals(0,sent.get(2)[i]);
        assertTrue(r.acknowledged);assertFalse(r.uncertain());
    }
    @Test public void malformedAckNoRepeatNoReadback(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jFaultClear.Result r=Mems2jFaultClear.run(faults(),(cmd,expected,timeout,pending)->{
            sent.add(cmd);if(cmd[0]==0x27)return Hex.bytes(0x67,1,0,0);
            if(cmd[0]==0x31)return Hex.bytes(0x71,0xcb,1);return expected;
        },()->false);
        assertEquals(3,sent.size());assertTrue(r.attempted);assertFalse(r.acknowledged);assertTrue(r.uncertain());assertNull(r.after);
    }
    @Test public void incompleteBaselineNoCommand(){
        Mems2jFaultClear.Result r=Mems2jFaultClear.run(Hex.bytes(0x61,0x19),(a,b,c,d)->{fail();return null;},()->false);
        assertFalse(r.attempted);assertFalse(r.sessionAttempted);
    }
}
