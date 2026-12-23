package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;

public class RoscoInputObservationTest {
    private static RoscoSample frame(int rpm,int pn,int ac){
        byte[] a=new byte[26];a[0]=26;a[1]=(byte)(rpm>>8);a[2]=(byte)rpm;a[11]=(byte)pn;a[12]=(byte)ac;
        return new RoscoSample(a,null,false,0);
    }
    private static void stage(RoscoInputObservation o,long at,int first,int second,int third,boolean ac){
        assertTrue(o.begin(at));
        int[] values={first,second,third};
        for(int i=0;i<3;i++)assertTrue(o.add(frame(0,ac?0:values[i],ac?values[i]:0),at+100+i*250));
    }
    @Test public void pnMaskedBitAndReturnWithoutPolarityAssumption(){
        RoscoInputObservation o=new RoscoInputObservation(false,100);
        stage(o,200,32,32,32,false);stage(o,1000,0,0,0,false);stage(o,1800,32,32,32,false);
        assertTrue(o.done());assertTrue(o.result().contains("aller-retour observée"));assertTrue(o.result().contains("masque brut 32"));
    }
    @Test public void acRejectsInvalidAndDetectsNoChangeOrInstability(){
        RoscoInputObservation o=new RoscoInputObservation(true,100);
        stage(o,200,1,1,1,true);stage(o,1000,1,1,1,true);stage(o,1800,1,1,1,true);
        assertTrue(o.result().contains("Aucune commutation"));
        o=new RoscoInputObservation(true,100);stage(o,200,0,1,0,true);stage(o,1000,1,1,1,true);stage(o,1800,0,0,0,true);
        assertTrue(o.result().contains("Signal instable"));
        o=new RoscoInputObservation(true,100);o.begin(200);assertFalse(o.add(frame(0,0,2),300));
    }
    @Test public void missingMaskOrEngineRunningInterrupt(){
        RoscoInputObservation o=new RoscoInputObservation(false,100);stage(o,200,4,4,4,false);
        o.begin(1000);assertFalse(o.add(frame(0,8,0),1100));assertTrue(o.error().contains("masque"));
        o=new RoscoInputObservation(false,100);o.begin(200);assertFalse(o.add(frame(500,0,0),300));
    }
    @Test public void stagesAreExplicitAndControllerFinishesAfterThird(){
        RoscoSensorObservation o=new RoscoSensorObservation();o.record(frame(0,0,0),100);assertTrue(o.start(RoscoSensorObservation.Mode.AC,0,110));
        o.record(frame(0,0,0),150);assertTrue(o.canAdvance(150));
        for(int j=0;j<3;j++){
            long time=200+j*800;assertTrue(o.advance(time));
            for(int i=0;i<3;i++)o.record(frame(0,0,j==1?1:0),time+100+i*250);
        }
        assertFalse(o.active());assertTrue(o.status().contains("aller-retour observée"));assertEquals(1,o.drainNotes().size());
    }
}
