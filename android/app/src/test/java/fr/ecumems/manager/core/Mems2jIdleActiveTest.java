package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jIdleActiveTest {
    @Test public void runningConditionsRequireFreshCompleteSnapshot(){
        Mems2jIdleActive.Snapshot s=new Mems2jIdleActive.Snapshot();s.rpm=850;s.position=40;s.settings=true;s.engine=1;
        assertFalse(s.safe(501,1000));s.complete=true;assertTrue(s.safe(501,1000));assertTrue(s.zeroCorrection());assertTrue(s.closedLoop());
        s.switches=8;assertFalse(s.safe(501,1000));s.switches=0;s.outputs=0x200;assertFalse(s.safe(501,1000));
        s.outputs=0;s.rpm=1001;assertFalse(s.safe(501,1000));
    }
    private static final class B5Fake implements Mems2jIac.Transport{
        long now;int forceCalls,releaseCalls,rpmReads;boolean active,failRelease;
        public byte[] read(byte[] cmd,byte[] expected,int timeout){throw new AssertionError("Only bounded reads");}
        public byte[] ram(int address,int count,boolean cleanup){return mask();}
        public byte[] ramBounded(int address,int count,long deadline){now+=20;return mask();}
        private byte[] mask(){return active?Hex.bytes(0x63,0,0x20,0,0,0,0x20,0,0):Hex.bytes(0x63,0,0,0,0,0,0,0,0);}
        public boolean unresolved(){return false;}
        public void prepare(){}
        public boolean prepareBounded(long deadline){now+=20;return now<deadline;}
        public byte[] active(byte[] cmd,byte[] expected,long deadline){
            now+=20;int id=Hex.u(cmd[1]);
            if(Hex.u(cmd[0])==0x30){forceCalls++;active=true;return expected;}
            if(id==0x18)return Hex.bytes(0x61,id,3);
            if(id==0x09){rpmReads++;int rpm=active&&rpmReads>=4?1100:850;return Hex.bytes(0x61,id,rpm>>>8,rpm&255);}
            if(id==0x12)return Hex.bytes(0x61,id,0,40);
            if(id==0x14)return Hex.bytes(0x61,id,1);
            if(id==0x3a)return Hex.bytes(0x61,id,0,0,0,0,0,0);
            return Hex.bytes(0x61,id,0,0);
        }
        public byte[] release(byte[] cmd,byte[] expected){releaseCalls++;assertArrayEquals(Hex.bytes(0x30,0xb5,0),cmd);if(!failRelease)active=false;return expected;}
        public boolean releaseAmbiguous(){return false;}
    }
    @Test public void b5StopsOnLostConditionsAndChecksActualMask(){
        for(boolean fail:new boolean[]{false,true}){
            B5Fake f=new B5Fake();f.failRelease=fail;
            Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_B5,0,0));
            Mems2jIdleActive.runB5(r,f,"ADJMP002",()->false,()->f.now,ms->f.now+=ms,s->{});
            assertEquals(1,f.forceCalls);assertEquals(1,f.releaseCalls);assertEquals(fail,r.uncertain());
            assertTrue(r.detail.contains(fail?"masque final non confirmé":"masque final nul reçu"));
        }
    }
    @Test public void unknownMapDoesNotForceB5(){
        B5Fake f=new B5Fake();
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_B5,0,0));
        Mems2jIdleActive.runB5(r,f,"UNKNOWN",()->false,()->f.now,ms->f.now+=ms,s->{});
        assertEquals(0,f.forceCalls);assertEquals(0,f.releaseCalls);assertFalse(r.attempted);
    }
    @Test public void b5NeedsExclusiveMaskAndValue(){
        assertNull(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0)));
        assertTrue(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0,0x20,0,0,0,0x20,0,0)).b5());
        assertFalse(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0,0x20,0,1,0,0x20,0,0)).b5());
        assertFalse(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0,0x20,0,0,0,0,0,0)).b5());
        assertTrue(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0,0,0,0,0,0,0,0)).normal());
    }
}
