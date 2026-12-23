package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jFaultGuidanceTest{
    @Test public void incompletePayloadCannotAuthorizeGuidance(){
        assertEquals(Mems2jFaultGuidance.State.INCOMPLETE,Mems2jFaultGuidance.analyze(0,null).state);
        assertEquals(Mems2jFaultGuidance.State.INCOMPLETE,Mems2jFaultGuidance.analyze(0,Hex.bytes(0x61,0x19,0)).state);
    }
    @Test public void separateHistoryDetectionAndPresent(){
        byte[] p=new byte[28];p[0]=0x61;p[1]=0x19;p[5]=1;
        assertEquals(Mems2jFaultGuidance.State.HISTORICAL_ONLY,Mems2jFaultGuidance.analyze(0,p).state);
        p[23]=8;assertEquals(Mems2jFaultGuidance.State.DETECTED_ONLY,Mems2jFaultGuidance.analyze(0,p).state);
        p[13]=1;assertEquals(Mems2jFaultGuidance.State.PRESENT,Mems2jFaultGuidance.analyze(0,p).state);
        assertTrue(Mems2jFaultGuidance.analyze(0,p).offerLastPost());
        assertEquals(Mems2jFaultGuidance.State.NO_DOCUMENTED_FAULT,Mems2jFaultGuidance.analyze(1,p).state);
    }
    @Test public void oilSecondaryHistoryAndLambdaPresent(){
        byte[] p=new byte[28];p[0]=0x61;p[1]=0x19;p[25]=4;
        assertEquals(Mems2jFaultGuidance.State.HISTORICAL_ONLY,Mems2jFaultGuidance.analyze(7,p).state);
        p[13]=16;assertEquals(Mems2jFaultGuidance.State.PRESENT,Mems2jFaultGuidance.analyze(4,p).state);
        assertFalse(Mems2jFaultGuidance.analyze(4,p).offerLastPost());
    }
}
