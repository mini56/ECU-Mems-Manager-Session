package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.io.IOException;

public class RoscoAdjustmentTest {
    private static RoscoSample sample(int correction){
        byte[] a=new byte[26],b=new byte[32];a[0]=26;b[0]=32;b[11]=(byte)correction;
        return new RoscoSample(a,b,true,1);
    }
    private static class Fake implements RoscoAdjustment.Transport{
        final List<Integer> commands=new ArrayList<>();
        boolean stationary=true,timeout,readFailure,stopped;
        int reply=0,reads;
        @Override public boolean stationary(){return stationary;}
        @Override public int command(RoscoWorkshop.Action a)throws IOException{commands.add(a.on);if(timeout)throw new IOException("timeout");return reply;}
        @Override public RoscoSample readback()throws IOException{reads++;if(readFailure)throw new IOException("lecture");return sample(128);}
        RoscoAdjustment.Result run(RoscoWorkshop.Action a){return RoscoAdjustment.run(a,sample(140),this,()->stopped);}
    }
    @Test public void resetAndSaveHaveDistinctSingleCommands(){
        Fake f=new Fake();RoscoAdjustment.Result r=f.run(RoscoWorkshop.Action.RESET_ADAPTATIONS);
        assertEquals(Arrays.asList(0x0f),f.commands);assertTrue(r.acknowledged());assertTrue(r.readbackComplete);assertFalse(r.uncertain());assertEquals(1,f.reads);
        assertTrue(r.comparison().contains("96.0 → 0.0"));
        f=new Fake();r=f.run(RoscoWorkshop.Action.SAVE_ADAPTATIONS);assertEquals(Arrays.asList(0x81),f.commands);assertTrue(r.acknowledged());assertEquals(1,f.reads);
    }
    @Test public void nonzeroIsNotAckAndNeverRetried(){
        Fake f=new Fake();f.reply=1;RoscoAdjustment.Result r=f.run(RoscoWorkshop.Action.RESET_ADAPTATIONS);
        assertFalse(r.acknowledged());assertTrue(r.readbackComplete);assertFalse(r.uncertain());assertEquals(1,f.commands.size());
    }
    @Test public void stationaryAndCancelCheckedBeforeWrite(){
        Fake f=new Fake();f.stationary=false;assertFalse(f.run(RoscoWorkshop.Action.SAVE_ADAPTATIONS).attempted);assertTrue(f.commands.isEmpty());
        f=new Fake();f.stopped=true;assertFalse(f.run(RoscoWorkshop.Action.RESET_ADAPTATIONS).attempted);assertTrue(f.commands.isEmpty());
    }
    @Test public void timeoutNoRetryNoReadbackAndFailedReadPreservesAck(){
        Fake f=new Fake();f.timeout=true;RoscoAdjustment.Result r=f.run(RoscoWorkshop.Action.RESET_ADAPTATIONS);
        assertTrue(r.uncertain());assertEquals(1,f.commands.size());assertEquals(0,f.reads);
        f=new Fake();f.readFailure=true;r=f.run(RoscoWorkshop.Action.SAVE_ADAPTATIONS);
        assertTrue(r.acknowledged());assertTrue(r.uncertain());assertEquals(1,f.commands.size());assertEquals(1,f.reads);
    }
}
