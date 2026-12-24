package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoIacMoveTest {
    @Test public void manualTargetAndRelease(){
        int[] pos={10},release={0};byte[] frame=new byte[26];frame[0]=26;
        RoscoIacMove.Result r=RoscoIacMove.run(RoscoWorkshop.Action.IAC_TARGET,13,new RoscoWorkshop.StepperTransport(){
            public int position(){return pos[0];}
            public RoscoWorkshop.Safety sample(){return RoscoWorkshop.Safety.from80(frame,0);}
            public void step(boolean opening){pos[0]+=opening?1:-1;}
            public boolean release(){release[0]++;return true;}
        },()->false,()->0);
        assertEquals(3,r.steps);assertEquals(1,release[0]);assertEquals(13,r.afterRelease);assertFalse(r.uncertain());
    }
    @Test public void range(){assertFalse(RoscoIacMove.validTarget(181));assertTrue(RoscoIacMove.validTarget(180));}
}
