package fr.ecumems.manager.core;
import org.junit.Test;
import java.io.IOException;
import static org.junit.Assert.*;
public class Mems2jTimedOutputTest {
    static final class Fake implements Mems2jTimedOutput.Transport {
        long time;int starts,releases,logical;boolean fail,stop,unresolved;
        @Override public byte[] read(byte[] cmd,byte[] expected,int timeout){return Hex.u(cmd[1])==0x18?Hex.bytes(0x61,0x18,3):Hex.bytes(0x61,0x09,0,0);}
        @Override public void prepare(){}
        @Override public byte[] start(byte[] cmd,byte[] expected)throws IOException{starts++;if(fail)throw new IOException("lost");return expected;}
        @Override public byte[] release(byte[] cmd,byte[] expected){releases++;assertEquals(3,cmd.length);assertEquals(0,cmd[2]);return expected;}
        @Override public Mems2jTimedOutput.State logical(int id,boolean cleanup){logical++;return cleanup?Mems2jTimedOutput.State.NORMAL:Mems2jTimedOutput.State.ON;}
        @Override public boolean unresolved(){return unresolved;}
        @Override public void pause(int ms){time+=ms;}
    }
    @Test public void forceThenRelease(){Fake f=new Fake();Mems2jTimedOutput.Result r=Mems2jTimedOutput.run(0xa1,1,f,()->false,()->f.time);assertEquals(1,f.starts);assertEquals(1,f.releases);assertEquals(1000,f.time);assertFalse(r.uncertain());}
    @Test public void uncertainStartStillReleases(){Fake f=new Fake();f.fail=true;Mems2jTimedOutput.Result r=Mems2jTimedOutput.run(0xa1,1,f,()->false,()->f.time);assertEquals(1,f.releases);assertTrue(r.ambiguous);assertTrue(r.uncertain());}
    @Test public void earlyStopStillReleases(){Fake f=new Fake();Mems2jTimedOutput.Result r=Mems2jTimedOutput.run(0xa1,1,f,()->f.time>=250,()->f.time);assertEquals(1,f.releases);assertTrue(r.interrupted);}
    @Test public void purgeWordAndShortRelease(){assertArrayEquals(Hex.bytes(0x30,0xb1,0xff,0x27,0x10),Mems2jTimedOutput.start(0xb1,10000));assertArrayEquals(Hex.bytes(0x30,0xb1,0),Mems2jTimedOutput.release(0xb1));}
    @Test public void logicalReadbackIsNotPhysical(){assertEquals(Mems2jTimedOutput.State.ON,Mems2jTimedOutput.state(0xa1,Hex.bytes(0x63,0,0,0,2,0,0,0,2)));assertEquals(Mems2jTimedOutput.State.NORMAL,Mems2jTimedOutput.state(0xa1,Hex.bytes(0x63,0,0,0,0,0,0,0,2)));assertEquals(-1,Mems2jTimedOutput.maskAddress("UNKNOWN"));}
}
