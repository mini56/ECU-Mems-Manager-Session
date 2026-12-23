package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

public class RoscoTimedOutputTest {
    private static class Fake implements RoscoWorkshop.OutputTransport {
        final List<String> operations=new ArrayList<>();long now;boolean stopped,running,failOn,failOff,stopOn;
        @Override public RoscoWorkshop.Safety sample(){
            operations.add("sample");byte[] p=new byte[26];p[0]=26;if(running)p[25]=1;
            return RoscoWorkshop.Safety.from80(p,10);
        }
        @Override public int on(RoscoWorkshop.Action a)throws IOException{operations.add("on:"+a.on);if(stopOn)stopped=true;if(failOn)throw new IOException("on lost");return 0;}
        @Override public int off(RoscoWorkshop.Action a)throws IOException{operations.add("off:"+a.off);if(failOff)throw new IOException("off lost");return 0;}
        @Override public boolean release(){operations.add("release");return true;}
        @Override public void pause(int ms){now+=ms;}
        RoscoWorkshop.OutputResult run(){return RoscoWorkshop.output(RoscoWorkshop.Action.FAN1,this,()->stopped,()->now);}
    }
    @Test public void sequenceIsBoundedAndExclusive(){
        Fake f=new Fake();RoscoWorkshop.OutputResult r=f.run();
        assertTrue(r.complete());assertEquals(1000,f.now);
        assertEquals(java.util.Arrays.asList("sample","on:29","off:13","release"),f.operations);
    }
    @Test public void manualStopDoesNotSkipOffOrRelease(){
        Fake f=new Fake();f.stopOn=true;RoscoWorkshop.OutputResult r=f.run();
        assertTrue(r.interrupted);assertFalse(r.complete());assertTrue(r.released);
        assertEquals(0,f.now);assertEquals(4,f.operations.size());
    }
    @Test public void noActuationWhileCrankTurning(){
        Fake f=new Fake();f.running=true;RoscoWorkshop.OutputResult r=f.run();
        assertFalse(r.attempted);assertEquals(1,f.operations.size());
    }
    @Test public void releaseStillAttemptedAfterMissingOnOrOff(){
        Fake f=new Fake();f.failOn=true;RoscoWorkshop.OutputResult r=f.run();
        assertTrue(r.uncertain());assertEquals(4,f.operations.size());assertEquals("release",f.operations.get(3));
        f=new Fake();f.failOff=true;r=f.run();
        assertTrue(r.uncertain());assertTrue(r.released);assertFalse(r.offReceived);
    }
}
