package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;

public class RoscoLambdaObservationTest {
    private static RoscoSample frame(int rpm,int mvRaw,int frequency,int duty,int status,int loop,int len){
        byte[] a=new byte[26],b=new byte[len];a[0]=26;a[1]=(byte)(rpm>>8);a[2]=(byte)rpm;b[0]=(byte)len;
        if(len>6)b[6]=(byte)mvRaw;if(len>7)b[7]=(byte)frequency;if(len>8)b[8]=(byte)duty;if(len>9)b[9]=(byte)status;if(len>10)b[10]=(byte)loop;
        return new RoscoSample(a,b,false,0);
    }
    private static RoscoSample sample(int raw,int freq,int duty,int status,int loop){return frame(800,raw,freq,duty,status,loop,11);}
    private static String cycle(boolean regulation,int freq,int duty,int status,int loop){
        RoscoLambdaObservation o=new RoscoLambdaObservation(regulation);
        o.add(sample(20,freq,duty,status,loop),100);o.add(sample(160,freq,duty,status,loop),2600);o.add(sample(20,freq,duty,status,loop),5100);
        return o.result(5100);
    }
    @Test public void activityQualifiedOnlyWithConsistentStatusAndClosedLoop(){
        assertTrue(cycle(false,0,255,1,1).contains("Activité lambda observée"));
        assertTrue(cycle(true,12,50,1,1).contains("Activité lambda et mesures de régulation observées"));
        assertTrue(cycle(true,0,50,1,1).contains("régulation non concluante"));
        assertTrue(cycle(true,255,50,1,1).contains("régulation non concluante"));
        assertTrue(cycle(true,12,101,1,1).contains("régulation non concluante"));
        assertTrue(cycle(false,12,50,1,0).contains("insuffisantes"));
    }
    @Test public void repeatedBinaryFaultSeparateFromPhysicalDiagnosis(){
        assertTrue(cycle(false,10,50,0,0).contains("État défaut lambda répété"));
        assertTrue(cycle(false,10,50,2,1).contains("contradictoires"));
    }
    @Test public void openOrMissingBreaksConsecutiveChanges(){
        RoscoLambdaObservation o=new RoscoLambdaObservation(true);
        o.add(sample(20,12,50,1,1),100);o.add(sample(140,12,50,1,0),1800);
        o.add(sample(100,12,50,1,1),3500);o.add(frame(800,0,0,0,0,0,6),4300);
        o.add(sample(140,12,50,1,1),5100);
        String r=o.result(5100);assertTrue(r.contains("variations consécutives 0"));assertTrue(r.contains("insuffisantes"));
    }
    @Test public void fiveSecondsAndFreshnessRequiredAndEngineStopInterrupts(){
        RoscoSensorObservation o=new RoscoSensorObservation();o.record(sample(20,12,50,1,1),100);
        assertTrue(o.start(RoscoSensorObservation.Mode.LAMBDA,0,110));o.record(sample(20,12,50,1,1),200);
        o.record(sample(160,12,50,1,1),2700);o.record(sample(20,12,50,1,1),5199);assertFalse(o.ready(5199));
        o.record(sample(20,12,50,1,1),5200);assertTrue(o.ready(5200));assertFalse(o.ready(8201));
        o.record(frame(0,20,12,50,1,1,11),5300);assertFalse(o.active());assertTrue(o.status().contains("incomplet"));
    }
}
