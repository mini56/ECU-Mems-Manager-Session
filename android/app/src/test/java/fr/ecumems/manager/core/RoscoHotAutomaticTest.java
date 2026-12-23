package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.io.IOException;

public class RoscoHotAutomaticTest {
    private static RoscoHotAdjustment.Sample sample(int hot,int pos){
        return new RoscoHotAdjustment.Sample(850,145,0,hot,0,0,pos);
    }
    private static class Fake implements RoscoHotAdjustment.Transport{
        final List<Integer> commands=new ArrayList<>();
        int hot=20,pos=30,step=2,replyOffset=0,reads,failOn=0;boolean stopped,stopAfterWrite;
        long now=0,stepTime=0;
        @Override public RoscoHotAdjustment.Sample read(long deadline){reads++;return sample(hot,pos);}
        @Override public int command(int cmd,long deadline)throws IOException{
            commands.add(cmd);if(failOn==commands.size())throw new IOException("timeout");
            hot+=cmd==0x89?step:-step;now+=stepTime;if(stopAfterWrite)stopped=true;return hot+replyOffset;
        }
        RoscoHotAdjustment.Result run(){return RoscoHotAdjustment.run(RoscoWorkshop.Action.HOT_AUTOMATIC,this,()->stopped,()->now);}
    }
    @Test public void fixedPlanAndReachedNoSave(){
        Fake f=new Fake();RoscoHotAdjustment.Result r=f.run();
        assertTrue(r.autoReached);assertEquals(30,r.target);assertEquals(4,r.attempts);assertEquals(4,r.progression.size());assertEquals(5,f.reads);
        assertEquals(Arrays.asList(0x89,0x89,0x89,0x89),f.commands);assertFalse(r.uncertain());
        f=new Fake();f.hot=40;r=f.run();assertTrue(r.autoReached);assertEquals(Arrays.asList(0x8a,0x8a,0x8a,0x8a),f.commands);
    }
    @Test public void alreadyOrConflictNeverSends(){
        Fake f=new Fake();f.hot=28;assertTrue(f.run().autoAlready);assertTrue(f.commands.isEmpty());
        f=new Fake();f.hot=60;f.pos=100;RoscoHotAdjustment.Result r=f.run();assertFalse(r.autoReached);assertTrue(f.commands.isEmpty());assertEquals(50,r.target);
    }
    @Test public void noProgressOrMismatchStopsWithoutNewOrder(){
        Fake f=new Fake();f.step=0;RoscoHotAdjustment.Result r=f.run();assertFalse(r.autoReached);assertEquals(1,f.commands.size());assertTrue(r.readback);
        f=new Fake();f.replyOffset=1;r=f.run();assertFalse(r.autoReached);assertEquals(1,f.commands.size());assertTrue(r.readback);
        f=new Fake();f.replyOffset=-22;r=f.run();assertFalse(r.autoReached);assertEquals(1,f.commands.size());
        f=new Fake();f.step=20;r=f.run();assertFalse(r.autoReached);assertEquals(1,f.commands.size());
    }
    @Test public void limitAndCancellationNeverCarryOldEvidence(){
        Fake f=new Fake();f.hot=254;f.pos=5;f.step=1;RoscoHotAdjustment.Result r=f.run();assertEquals(50,r.attempts);assertFalse(r.autoReached);
        f=new Fake();f.stepTime=14000;r=f.run();assertEquals(1,r.attempts);assertFalse(r.autoReached);
        f=new Fake();f.stopAfterWrite=true;r=f.run();assertTrue(r.uncertain());assertEquals(1,r.attempts);assertFalse(r.readback);
        f=new Fake();f.failOn=2;r=f.run();assertTrue(r.uncertain());assertEquals(2,r.attempts);assertNull(r.after);assertFalse(r.readback);assertEquals(-1,r.reply);
    }
}
