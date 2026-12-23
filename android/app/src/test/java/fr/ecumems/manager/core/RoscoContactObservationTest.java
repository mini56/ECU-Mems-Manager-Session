package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

public class RoscoContactObservationTest {
    private static RoscoSample frame(int rpm,int first,int second,int trim,boolean partial){
        byte[] a=new byte[partial?26:28],b=partial?null:new byte[12];a[0]=(byte)a.length;a[1]=(byte)(rpm>>8);a[2]=(byte)rpm;
        if(!partial){a[27]=(byte)second;b[0]=12;b[1]=(byte)first;b[11]=(byte)trim;}
        return new RoscoSample(a,b,false,0);
    }
    @Test public void actualPrimarySecondaryTrimAndVisualAreSeparate(){
        RoscoSensorObservation o=new RoscoSensorObservation();RoscoSample s=frame(0,64,0,123,false);
        o.record(s,100);assertTrue(o.start(RoscoSensorObservation.Mode.MIL,0,110));
        o.record(s,200);o.record(s,450);o.record(s,700);
        assertTrue(o.finishLamp(700,2));assertTrue(o.status().contains("64 à 64 brut"));assertTrue(o.status().contains("123 à 123 brut"));assertTrue(o.status().contains("Éteint"));
        assertTrue(o.status().contains("Aucun autotest interne"));
        assertEquals(1,o.drainNotes().size());
    }
    @Test public void missingFieldsNotZerosAndEngineRunningInterrupts(){
        RoscoContactObservation c=new RoscoContactObservation();RoscoSample s=frame(0,0,0,0,true);
        c.add(s,100);c.add(s,350);c.add(s,600);
        assertTrue(c.result(600,-1).contains("Contact 7D/01 : -- ; absentes 3"));
        assertFalse(c.add(frame(500,1,0,128,false),700));
    }
    @Test public void activeLampPathsUseSameDocumentedPairAndRelease(){
        for(RoscoWorkshop.Action action:new RoscoWorkshop.Action[]{RoscoWorkshop.Action.MIL_LAMP,RoscoWorkshop.Action.AMBIENT_LAMP}){
            List<Integer> commands=new ArrayList<>();final long[] time={0};
            RoscoWorkshop.OutputResult r=RoscoWorkshop.output(action,new RoscoWorkshop.OutputTransport(){
                @Override public RoscoWorkshop.Safety sample(){byte[] p=new byte[26];p[0]=26;return RoscoWorkshop.Safety.from80(p,10);}
                @Override public int on(RoscoWorkshop.Action a){commands.add(a.on);return 0;}
                @Override public int off(RoscoWorkshop.Action a){commands.add(a.off);return 0;}
                @Override public boolean release(){commands.add(0xf4);return true;}
                @Override public void pause(int millis){time[0]+=millis;}
            },()->false,()->time[0]);
            assertTrue(r.complete());assertEquals(Arrays.asList(0x30,0x20,0xf4),commands);assertEquals(1000,time[0]);
        }
    }
}
