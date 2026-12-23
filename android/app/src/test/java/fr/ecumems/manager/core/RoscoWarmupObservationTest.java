package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;

public class RoscoWarmupObservationTest {
    private static RoscoSample frame(int rpm,int temp,int dtc){
        byte[] a=new byte[26];a[0]=26;a[1]=(byte)(rpm>>8);a[2]=(byte)rpm;a[3]=(byte)(temp+55);a[13]=(byte)dtc;
        return new RoscoSample(a,null,false,0);
    }
    @Test public void threeConsecutiveDistinctAndConfirmedCard(){
        RoscoSensorObservation o=new RoscoSensorObservation();o.record(frame(800,87,0),100);
        assertTrue(o.start(RoscoSensorObservation.Mode.WARMUP,1,110));
        o.record(frame(800,88,0),200);o.record(frame(800,90,0),450);o.record(frame(800,90,0),450);
        assertTrue(o.active());o.record(frame(800,90,0),700);
        assertFalse(o.active());assertTrue(o.status().contains("Cible thermique indicative observée"));assertEquals(1,o.drainNotes().size());
    }
    @Test public void unknownCardOrBrokenConsecutiveNeverCertifies(){
        RoscoWarmupObservation o=new RoscoWarmupObservation(0,100);
        o.add(frame(800,90,0),200);o.add(frame(800,90,0),450);o.add(frame(800,90,0),700);
        assertTrue(o.ready(700));assertFalse(o.reached(700));assertTrue(o.result(700).contains("sans confirmation"));
        o=new RoscoWarmupObservation(1,100);o.add(frame(800,88,0),200);o.add(frame(800,87,0),450);o.add(frame(800,90,0),700);o.add(frame(800,90,0),950);
        assertFalse(o.reached(950));o.add(frame(800,90,0),1200);assertTrue(o.reached(1200));
    }
    @Test public void observationStopsOnReceivedOverTemperatureFaultOrEngineStopped(){
        RoscoWarmupObservation o=new RoscoWarmupObservation(1,100);assertFalse(o.add(frame(800,111,0),200));
        o=new RoscoWarmupObservation(1,100);assertFalse(o.add(frame(800,90,1),200));
        o=new RoscoWarmupObservation(1,100);assertFalse(o.add(frame(0,90,0),200));
    }
    @Test public void invalidReadingBreaksSequenceAndExpires(){
        RoscoWarmupObservation o=new RoscoWarmupObservation(1,100);o.add(frame(800,90,0),200);o.add(frame(800,90,0),450);
        o.add(frame(800,200,0),700);assertFalse(o.ready(700));
        o.add(frame(800,90,0),950);assertFalse(o.reached(950));assertFalse(o.add(frame(800,90,0),3951));
        o=new RoscoWarmupObservation(1,100);assertFalse(o.add(frame(800,200,0),15101));
    }
}
