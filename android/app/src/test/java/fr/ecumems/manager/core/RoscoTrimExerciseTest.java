package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.io.IOException;
public class RoscoTrimExerciseTest{
    private static class Fake implements RoscoTrimExercise.Transport{
        int raw=128,reads,failOn=0,delta=1;boolean running,stop,stopAfterWrite,loseAfterWrite;
        final List<Integer> commands=new ArrayList<>();
        long now=0;
        @Override public RoscoTrimExercise.Sample read(long deadline){reads++;return new RoscoTrimExercise.Sample(!running,raw);}
        @Override public int command(int cmd,long deadline)throws IOException{
            commands.add(cmd);if(commands.size()==failOn)throw new IOException("timeout");
            raw+=cmd==0x79?delta:-delta;if(stopAfterWrite)stop=true;return 0;
        }
        RoscoTrimExercise.Result run(){return RoscoTrimExercise.run(this,()->stop,()->!loseAfterWrite||commands.isEmpty(),()->now);}
    }
    @Test public void directionAndExactRestoration(){
        Fake f=new Fake();RoscoTrimExercise.Result r=f.run();assertTrue(r.restored);assertFalse(r.uncertain());
        assertEquals(Arrays.asList(0x7a,0x79),f.commands);assertEquals(Integer.valueOf(128),r.finalValue);
        f=new Fake();f.raw=0;r=f.run();assertTrue(r.restored);assertEquals(Arrays.asList(0x79,0x7a),f.commands);
    }
    @Test public void cancelDuringWriteStillRestoresIfSafe(){
        Fake f=new Fake();f.stopAfterWrite=true;RoscoTrimExercise.Result r=f.run();assertTrue(r.restored);assertTrue(r.interrupted);assertEquals(2,f.commands.size());
        f=new Fake();f.stop=true;r=f.run();assertFalse(r.attempted);assertTrue(f.commands.isEmpty());
    }
    @Test public void noChangeNoInverseAndNoFalseRestoration(){
        Fake f=new Fake();f.delta=0;RoscoTrimExercise.Result r=f.run();assertTrue(r.unchanged);assertFalse(r.restored);assertEquals(1,f.commands.size());
    }
    @Test public void lostOrUnsafeNeverBlindlyWritesInverse(){
        Fake f=new Fake();f.loseAfterWrite=true;RoscoTrimExercise.Result r=f.run();assertTrue(r.uncertain());assertEquals(1,f.commands.size());
        f=new Fake();f.failOn=2;r=f.run();assertTrue(r.uncertain());assertEquals(2,f.commands.size());
        f=new Fake();f.running=true;r=f.run();assertFalse(r.attempted);assertTrue(f.commands.isEmpty());
    }
}
