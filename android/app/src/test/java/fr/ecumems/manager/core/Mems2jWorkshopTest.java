package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.*;
import static org.junit.Assert.*;
public class Mems2jWorkshopTest {
    @Test public void validTopologyAndOneShot(){
        assertFalse(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IGNITION,4,3).valid());
        Mems2jWorkshop.Request action=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.INJECTION,6,6);
        List<byte[]> sent=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(action,(cmd,expected,timeout,pending)->{
            sent.add(cmd);if(Hex.u(cmd[1])==0x18)return Hex.bytes(0x61,0x18,3);
            if(Hex.u(cmd[1])==0x09)return Hex.bytes(0x61,0x09,0,0);return expected;
        },()->false);
        assertEquals(3,sent.size());assertArrayEquals(Hex.bytes(0x31,0xc2,6),sent.get(2));assertTrue(r.acknowledged);assertFalse(r.mustClose());assertFalse(r.uncertain());
    }
    @Test public void runningEngineBlocksCommand(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IGNITION,4,2),(cmd,expected,timeout,pending)->{
            sent.add(cmd);return sent.size()==1?Hex.bytes(0x61,0x18,3):Hex.bytes(0x61,0x09,0,1);
        },()->false);
        assertEquals(2,sent.size());assertFalse(r.attempted);
    }
    @Test public void globalReleaseClosesWithoutRetries(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.RELEASE,0,0),(cmd,expected,timeout,pending)->{sent.add(cmd);return expected;},()->false);
        assertEquals(1,sent.size());assertArrayEquals(Hex.bytes(0x20),sent.get(0));assertTrue(r.mustClose());assertTrue(r.acknowledged);
    }
}
