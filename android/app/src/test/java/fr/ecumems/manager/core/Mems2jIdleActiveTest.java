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
    @Test public void activeStepperLimitsAndOutcomeDoNotInventCourse(){
        assertEquals(13,Mems2jIdleActive.availableSteps(20,100,13));
        assertEquals(10,Mems2jIdleActive.availableSteps(20,40,50));
        assertEquals(0,Mems2jIdleActive.availableSteps(40,40,25));
        assertEquals(0,Mems2jIdleActive.availableSteps(20,100,12));
        assertTrue(Mems2jIdleActive.validStepSample(20,22,24,24));
        assertFalse(Mems2jIdleActive.validStepSample(20,22,21,24));
        assertFalse(Mems2jIdleActive.validStepSample(20,22,25,24));
        assertTrue(Mems2jIdleActive.riseReached(800,1000,20,22));
        assertFalse(Mems2jIdleActive.riseReached(800,1000,20,20));
        Mems2jIdleActive.Snapshot s=new Mems2jIdleActive.Snapshot();s.complete=true;s.rpm=830;s.position=40;s.settings=true;s.engine=1;
        assertTrue(Mems2jIdleActive.finalMeanRestored(800,840,s));
        assertFalse(Mems2jIdleActive.finalMeanRestored(800,851,s));
        s.correction=1;assertFalse(Mems2jIdleActive.finalMeanRestored(800,840,s));
    }
    private static final class StepperFake implements Mems2jIac.Transport{
        final Mems2jIac.Layout l=Mems2jIac.layout("ADJMP002");
        long now;int forceCalls,releaseCalls,target=20;boolean active,badCorrection,failRelease;
        public byte[] read(byte[] cmd,byte[] expected,int timeout){throw new AssertionError("Only bounded reads");}
        public byte[] ram(int address,int count,boolean cleanup){return memory(address,count);}
        public byte[] ramBounded(int address,int count,long deadline){now+=20;return memory(address,count);}
        private byte[] memory(int address,int count){
            byte[] p=new byte[count+1];p[0]=0x63;
            if(address==l.ptr)p[2]=0x10;
            else if(address==0x100000+l.course)p[2]=100;
            else if(address==0x100000+l.force){p[1]=(byte)255;p[2]=(byte)255;}
            else if(address==0x100000+l.timeout)p[2]=100;
            else if(active&&address==l.flags){p[1+l.forceOffset]=(byte)l.forceMask;p[1+l.maskAddress-l.flags+1]=4;}
            else if(active&&address==l.maskAddress)p[2]=4;
            return p;
        }
        public boolean unresolved(){return false;}
        public void prepare(){}
        public boolean prepareBounded(long deadline){now+=20;return now<deadline;}
        public byte[] active(byte[] cmd,byte[] expected,long deadline){
            now+=20;int id=Hex.u(cmd[1]);
            if(Hex.u(cmd[0])==0x30){forceCalls++;target=KwpCodec.word(cmd,3);active=true;return expected;}
            if(id==0x18)return Hex.bytes(0x61,id,3);
            if(id==0x09){int rpm=active?1050:800;return Hex.bytes(0x61,id,rpm>>>8,rpm&255);}
            if(id==0x12)return Hex.bytes(0x61,id,0,active?target:20);
            if(id==0x14)return Hex.bytes(0x61,id,1);
            if(id==0x3a)return Hex.bytes(0x61,id,0,0,0,badCorrection?1:0,0,0);
            return Hex.bytes(0x61,id,0,0);
        }
        public byte[] release(byte[] cmd,byte[] expected){releaseCalls++;assertArrayEquals(Mems2jIac.longRelease(),cmd);if(!failRelease)active=false;return expected;}
        public boolean releaseAmbiguous(){return false;}
    }
    @Test public void activeStepperUsesOneStepThenChecksTenFinalSamples(){
        StepperFake f=new StepperFake();
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_STEPPER,0,13));
        Mems2jIdleActive.runStepper(r,f,"ADJMP002",()->false,()->f.now,ms->f.now+=ms,s->{});
        assertEquals(1,f.forceCalls);assertEquals(22,f.target);assertEquals(1,f.releaseCalls);assertFalse(r.uncertain());
        assertTrue(r.detail.contains("retour final 10/10"));assertTrue(r.detail.contains("Hausse et retour observés"));
    }
    @Test public void activeStepperRefusesUnqualifiedCorrectionAndUnverifiedRelease(){
        for(boolean fail:new boolean[]{false,true}){
            StepperFake f=new StepperFake();f.badCorrection=!fail;f.failRelease=fail;
            Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_STEPPER,0,13));
            Mems2jIdleActive.runStepper(r,f,"ADJMP002",()->false,()->f.now,ms->f.now+=ms,s->{});
            assertEquals(fail?1:0,f.forceCalls);assertEquals(fail?1:0,f.releaseCalls);assertEquals(fail,r.uncertain());
        }
    }
    @Test public void b5NeedsExclusiveMaskAndValue(){
        assertNull(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0)));
        assertTrue(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0,0x20,0,0,0,0x20,0,0)).b5());
        assertFalse(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0,0x20,0,1,0,0x20,0,0)).b5());
        assertFalse(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0,0x20,0,0,0,0,0,0)).b5());
        assertTrue(Mems2jIdleActive.decodeMask(Hex.bytes(0x63,0,0,0,0,0,0,0,0)).normal());
    }
}
