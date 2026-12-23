package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;

public class RoscoMapObservationTest {
    private static RoscoSample frame(int rpm,int map,boolean closed,int dtc){
        byte[] a=new byte[26];a[0]=26;a[1]=(byte)(rpm>>8);a[2]=(byte)rpm;a[7]=(byte)map;a[10]=(byte)(closed?0:1);a[14]=(byte)dtc;
        return new RoscoSample(a,null,false,0);
    }
    private static RoscoSensorObservation start(int ref,int transientRef){
        RoscoSensorObservation o=new RoscoSensorObservation();
        o.record(frame(800,40,true,0),100);
        assertTrue(o.start(RoscoSensorObservation.Mode.MAP,ref,transientRef,110));return o;
    }
    private static String cycle(int ref,int branch,int high,int low,int idle,int fault,int speed){
        RoscoSensorObservation o=start(ref,branch);
        for(int i=0;i<3;i++)o.record(frame(800,idle,true,fault),200+i*250);
        assertTrue(o.advance(800));
        o.record(frame(speed,high,false,0),900);
        o.record(frame(1400,low,true,0),1150);
        o.record(frame(800,idle,true,0),1400);
        assertTrue(o.ready(1400));
        return o.finish(1410);
    }
    @Test public void allReferenceRowsAndStrictCrossings(){
        assertEquals(46,RoscoMapObservation.IDLE_REFERENCES.length);assertEquals(11,RoscoMapObservation.TRANSIENT_REFERENCES.length);
        assertTrue(cycle(1,1,71,24,40,0,3501).contains("Contrôles MAP reçus dans la référence"));
        assertTrue(cycle(1,1,70,25,40,0,3600).contains("non concluant"));
        assertTrue(cycle(1,2,91,24,40,0,3600).contains("Contrôles MAP reçus dans la référence"));
        assertTrue(cycle(1,1,80,20,53,0,3600).contains("hors plage"));
    }
    @Test public void unknownOrHomologousNeverQualified(){
        assertTrue(cycle(0,0,80,20,40,0,3600).contains("Référence complète non établie"));
        assertTrue(cycle(13,3,80,20,40,0,3600).contains("indicative"));
        assertTrue(cycle(1,1,80,20,40,0x20,3600).contains("non qualifiée"));
        assertTrue(cycle(1,1,80,20,40,0,3500).contains("insuffisantes"));
    }
    @Test public void openedThrottleResetsIdleAndStaleOrStoppedIsIncomplete(){
        RoscoSensorObservation o=start(1,1);o.record(frame(800,40,true,0),200);o.record(frame(900,50,false,0),300);o.record(frame(800,40,true,0),400);
        assertFalse(o.advance(410));o.record(frame(800,40,true,0),500);o.record(frame(800,40,true,0),600);
        assertFalse(o.advance(3700));o.record(frame(0,40,true,0),3800);assertFalse(o.active());assertTrue(o.status().contains("incomplet"));
    }
}
