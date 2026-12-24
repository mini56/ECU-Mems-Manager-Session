package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoCurrentTrialTest {
    @Test public void actualOutputAndMeasurement(){
        RoscoCurrentMeasurement.Trial trial=new RoscoCurrentMeasurement.Trial(RoscoCurrentMeasurement.Output.FUEL,RoscoCurrentMeasurement.Reference.STANDARD,1000);
        assertEquals(RoscoWorkshop.Action.FUEL_PUMP,trial.action);
        assertTrue(trial.report(4000).contains("libération reçue"));
        assertNull(RoscoCurrentMeasurement.action(RoscoCurrentMeasurement.Output.BOTH_FANS));
    }
    @Test(expected=IllegalArgumentException.class) public void rejectParallelCombined(){
        new RoscoCurrentMeasurement.Trial(RoscoCurrentMeasurement.Output.BOTH_FANS,RoscoCurrentMeasurement.Reference.PARALLEL,1000);
    }
}
