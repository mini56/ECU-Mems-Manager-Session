package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.io.IOException;

public class RoscoHotAdjustmentTest {
    private static RoscoHotAdjustment.Sample sample(int hot,int pos,int rpm,int coolant,int dtc0,int dtc1){
        byte[] raw=new byte[26];raw[0]=26;raw[1]=(byte)(rpm>>8);raw[2]=(byte)rpm;raw[3]=(byte)(coolant+55);raw[13]=(byte)dtc0;raw[14]=(byte)dtc1;raw[16]=(byte)hot;raw[18]=(byte)pos;
        return RoscoHotAdjustment.Sample.fromFrame(raw);
    }
    private static class Fake implements RoscoHotAdjustment.Transport{
        final List<Integer> commands=new ArrayList<>();int reads,reply=21;boolean fail,stop;
        RoscoHotAdjustment.Sample before=sample(20,25,850,90,0,0),after=sample(21,25,850,90,0,0);
        @Override public RoscoHotAdjustment.Sample read(long deadline){return reads++==0?before:after;}
        @Override public int command(int cmd,long deadline)throws IOException{commands.add(cmd);if(fail)throw new IOException("timeout");return reply;}
        RoscoHotAdjustment.Result run(RoscoWorkshop.Action action){return RoscoHotAdjustment.run(action,this,()->stop,()->100L);}
    }
    @Test public void readOnlyKeepsZeroAndNeverSends(){
        Fake f=new Fake();f.before=sample(0,0,0,20,0,0);
        RoscoHotAdjustment.Result r=f.run(RoscoWorkshop.Action.HOT_COMPARE);assertTrue(r.readback);assertTrue(f.commands.isEmpty());assertEquals(Integer.valueOf(0),r.before.gap());
        assertNull(sample(255,0,0,20,0,0).gap());
    }
    @Test public void oneWriteAndRealMovementNoAssumedReplyUnit(){
        Fake f=new Fake();RoscoHotAdjustment.Result r=f.run(RoscoWorkshop.Action.HOT_INCREMENT);
        assertEquals(Arrays.asList(0x89),f.commands);assertEquals(2,f.reads);assertTrue(r.readback);assertFalse(r.uncertain());
        assertTrue(r.movement().contains("Δ HOTDBPOS 1"));assertTrue(r.movement().contains("Réduction écart absolu 1"));assertTrue(r.movement().contains("Réponse brute − IAC -4"));
        f=new Fake();f.run(RoscoWorkshop.Action.HOT_DECREMENT);assertEquals(Arrays.asList(0x8a),f.commands);
    }
    @Test public void unsafeOrStoppedNeverWrites(){
        Fake f=new Fake();f.before=sample(20,25,0,90,0,0);assertEquals(0,f.run(RoscoWorkshop.Action.HOT_INCREMENT).attempts);
        f=new Fake();f.before=sample(20,25,850,69,0,0);assertEquals(0,f.run(RoscoWorkshop.Action.HOT_INCREMENT).attempts);
        f=new Fake();f.before=sample(20,25,850,90,1,0);assertEquals(0,f.run(RoscoWorkshop.Action.HOT_INCREMENT).attempts);
        f=new Fake();f.stop=true;assertEquals(0,f.run(RoscoWorkshop.Action.HOT_INCREMENT).attempts);
    }
    @Test public void failedExchangeIsUncertainAndNeverRepeated(){
        Fake f=new Fake();f.fail=true;RoscoHotAdjustment.Result r=f.run(RoscoWorkshop.Action.HOT_INCREMENT);
        assertTrue(r.uncertain());assertEquals(1,f.commands.size());assertEquals(1,f.reads);
    }
}
