package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.ArrayList;
import java.util.List;
import java.io.IOException;

public class RoscoPulseTest {
    private static class Fake implements RoscoWorkshop.PulseTransport {
        final List<Integer> commands=new ArrayList<>();int reply=0;boolean fails,running,stopped;long now;
        @Override public RoscoWorkshop.Safety sample(){byte[] p=new byte[26];p[0]=26;if(running)p[25]=1;return RoscoWorkshop.Safety.from80(p,10);}
        @Override public int impulse(RoscoWorkshop.Action action)throws IOException{commands.add(action.on);if(fails)throw new IOException("timeout");return reply;}
        @Override public boolean release(){commands.add(0xf4);return true;}
        @Override public void pause(int millis){now+=millis;}
        RoscoWorkshop.PulseResult run(RoscoWorkshop.Action action){return RoscoWorkshop.pulse(action,this,()->stopped,()->now);}
    }
    @Test public void mpiPathsKeepTheirDistinctCommands(){
        int[] commands={0xef,0xda,0xdb};RoscoWorkshop.Action[] actions={RoscoWorkshop.Action.INJECTORS_MPI,RoscoWorkshop.Action.INJECTORS_14,RoscoWorkshop.Action.INJECTORS_23};
        for(int i=0;i<actions.length;i++){Fake f=new Fake();assertTrue(f.run(actions[i]).complete());assertEquals(java.util.Arrays.asList(commands[i],0xf4),f.commands);assertEquals(1000,f.now);}
    }
    @Test public void rejectedGroupReplyDoesNotHoldOrRetry(){
        Fake f=new Fake();f.reply=1;RoscoWorkshop.PulseResult r=f.run(RoscoWorkshop.Action.INJECTORS_14);
        assertTrue(r.received);assertFalse(r.accepted);assertFalse(r.complete());assertTrue(r.released);
        assertEquals(0,f.now);assertEquals(java.util.Arrays.asList(0xda,0xf4),f.commands);
    }
    @Test public void legacyAndCoilRepliesAreNotPhysicalConfirmation(){
        Fake f=new Fake();f.reply=77;RoscoWorkshop.PulseResult r=f.run(RoscoWorkshop.Action.IGNITION_COIL);
        assertTrue(r.received);assertEquals(0,f.now);assertTrue(r.description().contains("activation physique non confirmée"));assertEquals(java.util.Arrays.asList(0xf8,0xf4),f.commands);
        f=new Fake();f.run(RoscoWorkshop.Action.INJECTOR_LEGACY);assertEquals(java.util.Arrays.asList(0xf7,0xf4),f.commands);
    }
    @Test public void noPulseWhenRunningAndReleaseEvenAfterTimeout(){
        Fake f=new Fake();f.running=true;assertFalse(f.run(RoscoWorkshop.Action.INJECTORS_MPI).attempted);assertTrue(f.commands.isEmpty());
        f=new Fake();f.fails=true;RoscoWorkshop.PulseResult r=f.run(RoscoWorkshop.Action.INJECTORS_MPI);
        assertTrue(r.uncertain());assertEquals(java.util.Arrays.asList(0xef,0xf4),f.commands);
    }
}
