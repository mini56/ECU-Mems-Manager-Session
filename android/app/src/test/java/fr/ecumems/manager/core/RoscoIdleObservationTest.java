package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;

public class RoscoIdleObservationTest {
    private static RoscoSample frame(int speed,int coolant,int closed,int pos,int hot,int base,int dtc){
        byte[] a=new byte[26],b=new byte[16];a[0]=26;b[0]=16;
        a[1]=(byte)(speed>>8);a[2]=(byte)speed;a[3]=(byte)(coolant+55);a[10]=(byte)closed;a[13]=(byte)dtc;a[16]=(byte)hot;a[18]=(byte)pos;b[15]=(byte)base;
        return new RoscoSample(a,b,false,0);
    }
    private static String cycle(int ref,int band,int temp,int pos,int hot,int base,int dtc){
        RoscoIdleObservation o=new RoscoIdleObservation(ref,band);RoscoSample sample=frame(880,temp,0,pos,hot,base,dtc);
        o.add(sample,100);o.add(sample,2600);o.add(sample,5100);return o.result(5100);
    }
    @Test public void qualifiesReceptionAndUsesRawReferenceWithoutTolerance(){
        assertEquals(16,RoscoIdleObservation.REFERENCES.length);
        String r=cycle(1,1,90,30,40,20,0);
        assertTrue(r.contains("Réception complète"));assertTrue(r.contains("10 à 10 brut"));assertTrue(r.contains("30/40/60"));assertTrue(r.contains("875 tr/min"));
        assertTrue(cycle(15,3,100,30,40,20,0).contains("800 tr/min"));
        assertTrue(cycle(13,3,90,30,40,20,0).contains("10/20/55"));
    }
    @Test public void missingReferenceColdFaultOrInvalidCannotQualify(){
        assertTrue(cycle(0,0,90,30,40,20,0).contains("partielle"));
        assertTrue(cycle(1,1,87,30,40,20,0).contains("partielle"));
        assertTrue(cycle(1,1,111,30,40,20,0).contains("partielle"));
        assertTrue(cycle(1,1,90,255,40,20,0).contains("positions hors échelle 3"));
        assertTrue(cycle(1,1,90,30,40,20,1).contains("partielle"));
    }
    @Test public void controllerFinishesAutomaticallyAndStopsOnOpenContact(){
        RoscoSensorObservation o=new RoscoSensorObservation();RoscoSample s=frame(880,90,0,30,40,20,0);
        o.record(s,100);assertTrue(o.start(RoscoSensorObservation.Mode.IDLE,1,2,110));
        o.record(s,200);o.record(s,2700);o.record(s,5200);
        assertFalse(o.active());assertTrue(o.status().contains("Réception complète"));assertEquals(1,o.drainNotes().size());
        o.record(s,5300);assertTrue(o.start(RoscoSensorObservation.Mode.IDLE,1,2,5310));
        o.record(frame(1500,90,1,30,40,20,0),5400);assertFalse(o.active());assertTrue(o.status().contains("incomplet"));
    }
}
