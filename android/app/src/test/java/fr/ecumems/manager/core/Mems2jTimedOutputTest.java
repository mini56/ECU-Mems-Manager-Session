package fr.ecumems.manager.core;
import org.junit.Test;
import java.io.IOException;
import static org.junit.Assert.*;
public class Mems2jTimedOutputTest {
    static final class Fake implements Mems2jTimedOutput.Transport {
        long time;int starts,releases,logical;boolean fail,stop,unresolved,cycleMode,unknownFinal;int firstParameter=-1,lastParameter=-1;
        @Override public byte[] read(byte[] cmd,byte[] expected,int timeout){return Hex.u(cmd[1])==0x18?Hex.bytes(0x61,0x18,3):Hex.bytes(0x61,0x09,0,0);}
        @Override public void prepare(){}
        @Override public byte[] start(byte[] cmd,byte[] expected)throws IOException{starts++;lastParameter=Hex.u(cmd[2]);if(starts==1)firstParameter=lastParameter;if(fail)throw new IOException("lost");return expected;}
        @Override public byte[] release(byte[] cmd,byte[] expected){releases++;assertEquals(3,cmd.length);assertEquals(0,cmd[2]);return expected;}
        @Override public Mems2jTimedOutput.State logical(int id,boolean cleanup){logical++;return cleanup?(unknownFinal?Mems2jTimedOutput.State.UNKNOWN:Mems2jTimedOutput.State.NORMAL):cycleMode&&starts==1?Mems2jTimedOutput.State.OFF:Mems2jTimedOutput.State.ON;}
        @Override public boolean unresolved(){return unresolved;}
        @Override public void pause(int ms){time+=ms;}
    }
    @Test public void forceThenRelease(){Fake f=new Fake();Mems2jTimedOutput.Result r=Mems2jTimedOutput.run(0xa1,1,f,()->false,()->f.time);assertEquals(1,f.starts);assertEquals(1,f.releases);assertEquals(1000,f.time);assertFalse(r.uncertain());}
    @Test public void uncertainStartStillReleases(){Fake f=new Fake();f.fail=true;Mems2jTimedOutput.Result r=Mems2jTimedOutput.run(0xa1,1,f,()->false,()->f.time);assertEquals(1,f.releases);assertTrue(r.ambiguous);assertTrue(r.uncertain());}
    @Test public void earlyStopStillReleases(){Fake f=new Fake();Mems2jTimedOutput.Result r=Mems2jTimedOutput.run(0xa1,1,f,()->f.time>=250,()->f.time);assertEquals(1,f.releases);assertTrue(r.interrupted);}
    @Test public void instrumentCycleF0ThenFfWithMandatoryNormalReturn(){
        Fake f=new Fake();f.cycleMode=true;Mems2jTimedOutput.Result r=Mems2jTimedOutput.runCycle(0xb7,2000,f,()->false,()->f.time);
        assertEquals(2,f.starts);assertEquals(0xf0,f.firstParameter);assertEquals(0xff,f.lastParameter);assertEquals(1,f.releases);assertEquals(6000,f.time);assertTrue(r.cycleComplete);assertFalse(r.uncertain());
        Fake g=new Fake();g.cycleMode=true;g.unknownFinal=true;r=Mems2jTimedOutput.runCycle(0xba,2000,g,()->false,()->g.time);assertTrue(r.uncertain());
    }
    @Test public void instrumentCancelDuringFirstPhaseStillReleases(){
        Fake f=new Fake();f.cycleMode=true;Mems2jTimedOutput.Result r=Mems2jTimedOutput.runCycle(0xb7,2000,f,()->f.time>=2500,()->f.time);
        assertEquals(1,f.starts);assertEquals(1,f.releases);assertTrue(r.interrupted);assertFalse(r.cycleComplete);
    }
    @Test public void instrumentMaskBitsAreNotServiceOffsets(){
        assertEquals(Mems2jTimedOutput.State.ON,Mems2jTimedOutput.state(0xb7,Hex.bytes(0x63,0,0x80,0,0,0,0x80,0,0)));
        assertEquals(Mems2jTimedOutput.State.OFF,Mems2jTimedOutput.state(0xba,Hex.bytes(0x63,4,0,0,0,0,0,0,0)));
        assertFalse(Mems2jTimedOutput.cycleInterval(0xb7,45000));
    }
    @Test public void purgeWordAndShortRelease(){assertArrayEquals(Hex.bytes(0x30,0xb1,0xff,0x27,0x10),Mems2jTimedOutput.start(0xb1,10000));assertArrayEquals(Hex.bytes(0x30,0xb1,0),Mems2jTimedOutput.release(0xb1));}
    @Test public void logicalReadbackIsNotPhysical(){assertEquals(Mems2jTimedOutput.State.ON,Mems2jTimedOutput.state(0xa1,Hex.bytes(0x63,0,0,0,2,0,0,0,2)));assertEquals(Mems2jTimedOutput.State.NORMAL,Mems2jTimedOutput.state(0xa1,Hex.bytes(0x63,0,0,0,0,0,0,0,2)));assertEquals(-1,Mems2jTimedOutput.maskAddress("UNKNOWN"));}
}
