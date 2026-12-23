package fr.ecumems.manager.core;

import org.junit.Test;
import java.io.IOException;
import static org.junit.Assert.*;

public class RoscoTemperatureRecurrenceTest {
    private static byte[] frame(int dtc,boolean moving){
        byte[] a=new byte[26];a[0]=26;a[13]=(byte)dtc;if(moving)a[1]=1;return a;
    }
    static final class Fake implements RoscoTemperatureRecurrence.Transport {
        long time;int clears,reads,reply;boolean moving,fail;
        @Override public byte[] read(boolean baseline,long end)throws IOException{
            time+=50;reads++;if(fail&&!baseline)throw new IOException("lost");
            return frame(baseline?0x13:reads==2?0x21:0x10,moving);
        }
        @Override public int clear(long end){clears++;time+=20;return reply;}
        @Override public void pause(int ms){time+=ms;}
    }
    @Test public void recurrenceKeepsBaselineAndSeparateMasks(){
        Fake f=new Fake();RoscoTemperatureRecurrence.Result r=RoscoTemperatureRecurrence.run(f,()->false,()->f.time);
        assertTrue(r.complete());assertEquals(1,f.clears);assertEquals(0x13,r.before);assertEquals(0x10,r.after);
        assertEquals(0x31,r.seen);assertEquals(1,r.hits[0]);assertEquals(0,r.hits[1]);assertEquals(1,r.hits[3]);assertEquals(50,r.firstMs[0]);
        assertFalse(r.uncertain());assertFalse(r.add(0xff,r.lastMs));assertEquals(0x10,r.after);
    }
    @Test public void strictReceiptAndNoRetry(){
        Fake f=new Fake();f.reply=1;RoscoTemperatureRecurrence.Result r=RoscoTemperatureRecurrence.run(f,()->false,()->f.time);
        assertTrue(r.uncertain());assertFalse(r.complete());assertEquals(1,f.clears);assertEquals(1,f.reads);assertEquals(-1,r.after);
    }
    @Test public void runningEngineNeverCleared(){
        Fake f=new Fake();f.moving=true;RoscoTemperatureRecurrence.Result r=RoscoTemperatureRecurrence.run(f,()->false,()->f.time);
        assertTrue(r.interrupted);assertEquals(0,f.clears);
    }
    @Test public void cancelAfterClearPreservesEvidence(){
        Fake f=new Fake();RoscoTemperatureRecurrence.Result r=RoscoTemperatureRecurrence.run(f,()->f.time>=300,()->f.time);
        assertTrue(r.interrupted);assertFalse(r.complete());assertEquals(1,f.clears);assertEquals(0x13,r.before);
    }
    @Test public void missingPostClearFrameIsUncertain(){
        Fake f=new Fake();f.fail=true;RoscoTemperatureRecurrence.Result r=RoscoTemperatureRecurrence.run(f,()->false,()->f.time);
        assertTrue(r.uncertain());assertEquals(1,f.clears);assertEquals(-1,r.after);
    }
}
