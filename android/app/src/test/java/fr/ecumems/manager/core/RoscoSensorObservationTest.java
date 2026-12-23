package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;

public class RoscoSensorObservationTest {
    private static RoscoSample sample(int speed,int pot,int rotation,int dtc){
        byte[] a=new byte[26];a[0]=26;a[1]=(byte)(speed>>8);a[2]=(byte)speed;a[9]=(byte)pot;a[25]=(byte)rotation;a[14]=(byte)dtc;
        return new RoscoSample(a,null,false,0);
    }
    @Test public void tpsNeedsFreshStoppedBaselineAndDistinctReceipts(){
        RoscoSensorObservation o=new RoscoSensorObservation();o.record(sample(0,20,0,0),100);
        assertFalse(o.start(RoscoSensorObservation.Mode.TPS,1,1700));
        o.record(sample(0,20,0,0),1800);assertTrue(o.start(RoscoSensorObservation.Mode.TPS,1,1900));
        o.record(sample(0,20,0,0),2000);o.record(sample(0,150,0,0),2250);o.record(sample(0,20,0,0),2500);
        o.record(sample(0,255,0,0),2500);
        assertTrue(o.ready(2500));String result=o.finish(2500);
        assertTrue(result.contains("aller-retour observée"));assertTrue(result.contains("supérieure"));assertEquals(1,o.drainNotes().size());
    }
    @Test public void tpsInvalidOrRunningInterrupts(){
        RoscoSensorObservation o=new RoscoSensorObservation();o.record(sample(0,20,0,0),100);o.start(RoscoSensorObservation.Mode.TPS,0,110);
        o.record(sample(0,255,0,0),200);assertFalse(o.active());assertTrue(o.status().contains("incomplet"));
        o.record(sample(0,20,0,0),300);o.start(RoscoSensorObservation.Mode.TPS,0,310);
        o.record(sample(500,20,1,0),400);assertFalse(o.active());
    }
    @Test public void crankPairedEvidenceAndNoInferredFault(){
        RoscoSensorObservation o=new RoscoSensorObservation();o.record(sample(0,20,0,0),100);assertTrue(o.start(RoscoSensorObservation.Mode.CRANK,0,110));
        o.record(sample(0,20,0,0),200);o.record(sample(300,20,8,0),400);
        assertTrue(o.finish(410).contains("Rotation et signal reçus ensemble"));
    }
    @Test public void missingAndStaleOrDisconnectionInconclusive(){
        RoscoSensorObservation o=new RoscoSensorObservation();o.record(sample(0,20,0,0),100);o.start(RoscoSensorObservation.Mode.CRANK,0,110);
        o.record(sample(300,20,0,0),400);o.record(sample(350,20,0,0),500);
        assertTrue(o.finish(4000).contains("insuffisantes"));
        o.record(sample(0,20,0,0),4100);o.start(RoscoSensorObservation.Mode.CRANK,0,4200);
        o.close();assertTrue(o.status().contains("fin de session"));assertFalse(o.canStart(RoscoSensorObservation.Mode.CRANK,4201));
    }
}
