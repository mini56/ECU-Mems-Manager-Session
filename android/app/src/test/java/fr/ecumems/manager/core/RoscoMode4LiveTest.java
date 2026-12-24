package fr.ecumems.manager.core;
import org.junit.Test;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;
import static org.junit.Assert.*;
public final class RoscoMode4LiveTest {
    static final class Fake implements RoscoRapidInjection.Transport {
        int mode=0x50,block;boolean nextBlock,recovery=true;long time;int normalReads,restores,fastWords;
        boolean identity=true;
        public byte[] exchange(int cmd)throws IOException{
            if(nextBlock){nextBlock=false;block=cmd;return Hex.bytes(cmd);}
            if(cmd==0xf0)return Hex.bytes(0xf0,mode);
            if(cmd==0xf5){mode=0x14;return Hex.bytes(cmd);}
            if(cmd==0xc4){assertEquals(0x14,mode);mode=0x1e;return Hex.bytes(cmd);}
            assertEquals(0x1e,mode);
            if(cmd==0xdc){nextBlock=true;return Hex.bytes(cmd);}
            return Hex.bytes(cmd,0xe8,0x03); // 1000 raw, little endian
        }
        public Integer normalRpm(){assertEquals(0x50,mode);normalReads++;return 800;}
        public boolean stationary(){return false;}
        public void pause(int millis){time+=1000;}
        public boolean restore(boolean echo){restores++;if(recovery){mode=0x50;return true;}return false;}
        public boolean identityMatch(){assertEquals(0x50,mode);return identity;}
        public byte[] fastWord(int command,int exactLength){assertEquals(0x1e,mode);assertEquals(3,exactLength);time+=500;fastWords++;return Hex.bytes(command,1,2);}
    }
    @Test public void unknownFirmwareOnlyRawAndNoRpmDetour(){
        Fake f=new Fake();AtomicBoolean stop=new AtomicBoolean();List<RoscoMode4Probe.Reading> raw=new ArrayList<>();
        RoscoMode4Live.Result r=RoscoMode4Live.run(false,"",false,f,stop::get,()->f.time,raw::add,s->{assertNull(s.calculated);stop.set(true);});
        assertEquals(1,r.cycles);assertEquals(1,raw.size());assertEquals(0,raw.get(0).address);assertEquals(0,f.normalReads);assertTrue(r.normalConfirmed);
    }
    @Test public void knownProfileRefreshesRpmOnlyAfterReturnToNormal(){
        Fake f=new Fake();AtomicBoolean stop=new AtomicBoolean();List<RoscoMode4Live.Sample> received=new ArrayList<>();
        RoscoMode4Live.Result r=RoscoMode4Live.run(false,"ABEMR002",false,f,stop::get,()->f.time,raw->{},s->{received.add(s);if(received.size()==3)stop.set(true);});
        assertEquals(3,r.calculatedCycles);assertEquals(2,f.normalReads);assertEquals(2,f.restores);assertTrue(r.normalConfirmed);
    }
    @Test public void failedReturnCannotResumeNormalReads(){
        Fake f=new Fake();f.recovery=false;AtomicBoolean stop=new AtomicBoolean();
        RoscoMode4Live.Result r=RoscoMode4Live.run(false,"",false,f,stop::get,()->f.time,raw->{},s->stop.set(true));
        assertTrue(r.uncertain());assertEquals(0,f.normalReads);assertEquals(1,f.restores);
    }
    @Test public void rapidPhaseGateAndSameSessionIdentity(){
        Fake f=new Fake();
        RoscoRapidInjection.Result refused=RoscoRapidInjection.run(true,false,false,"AANMP002",false,f,()->false,()->f.time);
        assertFalse(refused.attempted);
        RoscoRapidInjection.Result phase1=RoscoRapidInjection.run(false,false,false,"AANMP002",false,f,()->false,()->f.time);
        assertTrue(phase1.phase1Ready);assertTrue(phase1.event);assertNull(phase1.baseMs);
        RoscoRapidInjection.Result phase2=RoscoRapidInjection.run(true,true,false,"AANMP002",false,f,()->false,()->f.time);
        assertTrue(phase2.event);assertNotNull(phase2.baseMs);assertNotNull(phase2.additiveMs);assertTrue(phase2.normalConfirmed);
        f.identity=false;
        RoscoRapidInjection.Result mismatch=RoscoRapidInjection.run(false,false,false,"AANMP002",false,f,()->false,()->f.time);
        assertFalse(mismatch.attempted);
    }
}
