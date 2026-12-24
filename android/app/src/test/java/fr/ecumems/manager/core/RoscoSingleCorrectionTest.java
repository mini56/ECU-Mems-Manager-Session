package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoSingleCorrectionTest {
    @Test public void actualCommandAndOneReadback(){
        int[] counter={0};int[] command={-1};
        RoscoSingleCorrection.Result result=RoscoSingleCorrection.run(RoscoWorkshop.Action.IDLE_SPEED_PLUS,new RoscoSingleCorrection.Transport(){
            public RoscoSingleCorrection.Sample read(long d){return new RoscoSingleCorrection.Sample(true,counter[0]++==0?128:129);}
            public int command(int c,long d){command[0]=c;return 0;}
        },()->false,()->0);
        assertEquals(0x91,command[0]);assertEquals(2,counter[0]);assertEquals(Integer.valueOf(129),result.after);assertFalse(result.uncertain());
    }
    @Test public void missingInitialDoesNotWrite(){
        RoscoSingleCorrection.Result result=RoscoSingleCorrection.run(RoscoWorkshop.Action.IGNITION_ADVANCE_MINUS,new RoscoSingleCorrection.Transport(){
            public RoscoSingleCorrection.Sample read(long d){return new RoscoSingleCorrection.Sample(true,null);}
            public int command(int c,long d){fail("no write");return -1;}
        },()->false,()->0);
        assertFalse(result.attempted);
        assertEquals(18,RoscoSingleCorrection.offset(RoscoWorkshop.Action.IGNITION_ADVANCE_MINUS));
    }
}
