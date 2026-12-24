package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoActuationObservationTest {
    @Test public void choicesFollowActualAction(){
        assertTrue(RoscoActuationObservation.choices(RoscoWorkshop.Action.INJECTORS_MPI)[1].contains("cliqué"));
        assertTrue(RoscoActuationObservation.choices(RoscoWorkshop.Action.FAN1)[2].contains("anormal"));
        assertTrue(RoscoActuationObservation.choices(RoscoWorkshop.Action.TACHOMETER)[1].contains("instrument"));
        assertTrue(RoscoActuationObservation.note(RoscoWorkshop.Action.FAN1,0).contains("non vérifié"));
        assertArrayEquals(RoscoContactObservation.LAMP_CYCLE_STATES,RoscoActuationObservation.choices(RoscoWorkshop.Action.MIL_LAMP));
    }
}
