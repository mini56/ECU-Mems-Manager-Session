package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jIdleFollowUpTest{
    @Test public void stepperNeedsCompleteRelease(){
        assertEquals(Mems2jIdleFollowUp.Advice.STEPPER_CIRCUIT,Mems2jIdleFollowUp.stepper(true,true,true,false,false,false));
        assertEquals(Mems2jIdleFollowUp.Advice.NONE,Mems2jIdleFollowUp.stepper(true,true,false,false,false,false));
        assertEquals(Mems2jIdleFollowUp.Advice.NONE,Mems2jIdleFollowUp.stepper(true,true,true,true,false,false));
    }
    @Test public void closedThrottleConditional(){
        assertEquals(Mems2jIdleFollowUp.Advice.CLOSED_THROTTLE,Mems2jIdleFollowUp.throttle(true,true,false,true,true,false,false,false));
        assertEquals(Mems2jIdleFollowUp.Advice.NONE,Mems2jIdleFollowUp.throttle(true,true,false,true,false,false,false,false));
        assertEquals(Mems2jIdleFollowUp.Advice.NONE,Mems2jIdleFollowUp.throttle(true,true,true,true,true,false,false,false));
        assertEquals(Mems2jIdleFollowUp.Advice.CHECK_AND_ADAPTATIONS,Mems2jIdleFollowUp.throttle(false,true,true,true,true,true,false,false));
        assertEquals(Mems2jIdleFollowUp.Advice.NONE,Mems2jIdleFollowUp.throttle(false,true,true,true,true,true,true,false));
    }
}
