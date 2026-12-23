package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.io.IOException;
import java.util.concurrent.atomic.AtomicBoolean;

public class RoscoWorkshopTest {
    private static class Fake implements RoscoWorkshop.StepperTransport {
        int position=20,steps,releases;boolean stalled,fail,started,releaseOk=true;
        AtomicBoolean cancel=new AtomicBoolean(false);boolean cancelFirst;
        @Override public int position(){return position;}
        @Override public RoscoWorkshop.Safety sample(){
            byte[] p=new byte[26];p[0]=26;p[9]=42;if(started)p[25]=1;
            return RoscoWorkshop.Safety.from80(p,10);
        }
        @Override public void step(boolean opening)throws IOException{
            steps++;if(fail)throw new IOException("no reply");
            if(!stalled)position+=opening?1:-1;
            if(cancelFirst)cancel.set(true);
        }
        @Override public boolean release(){releases++;return releaseOk;}
        RoscoWorkshop.StepperResult run(){return RoscoWorkshop.stepper(this,cancel::get,()->0);}
    }
    @Test public void outwardAndReturnAreBoundedAndReleased(){
        Fake f=new Fake();RoscoWorkshop.StepperResult r=f.run();
        assertTrue(r.complete);assertEquals(20,r.position);assertEquals(23,r.target);
        assertEquals(3,r.outward);assertEquals(3,r.returning);assertEquals(1,f.releases);
    }
    @Test public void stopOrStallNeverRepeatsSteps(){
        Fake f=new Fake();f.cancelFirst=true;RoscoWorkshop.StepperResult r=f.run();
        assertTrue(r.interrupted);assertTrue(r.released);assertFalse(r.restored);assertEquals(1,f.steps);assertEquals(1,f.releases);
        f=new Fake();f.stalled=true;r=f.run();
        assertFalse(r.complete);assertEquals(1,f.steps);assertTrue(r.uncertain());
    }
    @Test public void noActuationOnRunningCrankOrInvalidFreshness(){
        Fake f=new Fake();f.started=true;RoscoWorkshop.StepperResult r=f.run();
        assertFalse(r.attempted);assertEquals(0,f.steps);assertEquals(0,f.releases);
        assertFalse(RoscoWorkshop.Safety.from80(new byte[8],1).stationary);
        byte[] raw=new byte[26];raw[0]=26;
        assertFalse(RoscoWorkshop.Safety.from80(raw,401).stationary);
    }
    @Test public void releaseAttemptedOnMissingReplyOrUnconfirmedRelease(){
        Fake f=new Fake();f.fail=true;RoscoWorkshop.StepperResult r=f.run();
        assertTrue(r.communicationLost);assertEquals(1,f.releases);assertTrue(r.uncertain());
        f=new Fake();f.releaseOk=false;r=f.run();
        assertTrue(r.restored);assertFalse(r.released);assertTrue(r.uncertain());
    }
}
