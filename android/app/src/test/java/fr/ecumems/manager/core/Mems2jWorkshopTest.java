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
    @Test public void coilReadsStoredResultOnlyAfterExactAcknowledgement(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IGNITION,4,2),(cmd,expected,timeout,pending)->{
            sent.add(cmd);
            if(sent.size()==1)return Hex.bytes(0x61,0x18,3);
            if(sent.size()==2)return Hex.bytes(0x61,0x09,0,0);
            if(sent.size()==3)return Hex.bytes(0x71,0xc1);
            return Hex.bytes(0x73,0xc1,7,0x40,0);
        },()->false);
        assertEquals(4,sent.size());assertArrayEquals(Hex.bytes(0x31,0xc1,2),sent.get(2));assertArrayEquals(Hex.bytes(0x33,0xc1),sent.get(3));
        assertEquals(7,r.coilOpaque);assertEquals(16384,r.coilChargeRaw);assertEquals(-32768,r.coilChargeUs);
        assertFalse(r.uncertain());assertTrue(r.description().contains("Âge du résultat non établi"));
    }
    @Test public void coilDoesNotReadAfterRefusal(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IGNITION,4,2),(cmd,expected,timeout,pending)->{
            sent.add(cmd);return sent.size()==1?Hex.bytes(0x61,0x18,3):sent.size()==2?Hex.bytes(0x61,0x09,0,0):Hex.bytes(0x7f,0x31,0x22);
        },()->false);
        assertEquals(3,sent.size());assertTrue(r.refused);assertEquals(-1,r.coilOpaque);
    }
    @Test public void runningEngineBlocksCommand(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IGNITION,4,2),(cmd,expected,timeout,pending)->{
            sent.add(cmd);return sent.size()==1?Hex.bytes(0x61,0x18,3):Hex.bytes(0x61,0x09,0,1);
        },()->false);
        assertEquals(2,sent.size());assertFalse(r.attempted);
    }
    @Test public void batteryUsesThreeIndependentReadsOver500ms(){
        long[] time={0};int[] n={0};
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.BATTERY,0,0),(cmd,expected,timeout,pending)->{
            assertArrayEquals(Hex.bytes(0x21,0x10),cmd);n[0]++;int mv=11000+n[0];return Hex.bytes(0x61,0x10,0,0,mv>>>8,mv&255);
        },()->false,()->time[0],ms->time[0]+=ms);
        assertEquals(3,n[0]);assertEquals(500,r.observationMs);assertEquals(11001,r.minMv);assertTrue(r.description().contains("Minimum 11 V respecté"));
    }
    @Test public void romZeroIsNotFreshnessProof(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.ROM_TEST,0,0),(cmd,expected,timeout,pending)->{
            sent.add(cmd);return sent.size()==1?Hex.bytes(0x61,0x09,0,0):sent.size()==2?expected:Hex.bytes(0x73,0xc8,0);
        },()->false);
        assertEquals(3,sent.size());assertEquals(0,r.rawSelfTest);assertTrue(r.acknowledged);assertTrue(r.description().contains("ne certifie pas la réussite"));
    }
    @Test public void storedResultNoStart(){
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.COIL_RESULT,0,0),(cmd,expected,timeout,pending)->{
            assertArrayEquals(Hex.bytes(0x33,0xc1),cmd);return Hex.bytes(0x73,0xc1,2,0xff,0xff);
        },()->false);
        assertFalse(r.attempted);assertEquals(-1,r.coilChargeRaw);assertEquals(-2,r.coilChargeUs);
    }
    @Test public void globalReleaseClosesWithoutRetries(){
        List<byte[]> sent=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.RELEASE,0,0),(cmd,expected,timeout,pending)->{sent.add(cmd);return expected;},()->false);
        assertEquals(1,sent.size());assertArrayEquals(Hex.bytes(0x20),sent.get(0));assertTrue(r.mustClose());assertTrue(r.acknowledged);
    }
}
