package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Legacy5asVerificationTest {
    private Legacy5asVerification.Evidence evidence(int family,String job,String session,RoscoSignalObservation.ObservedState state){return new Legacy5asVerification.Evidence(family,job,session,state);}
    @Test public void distinctSessionsAndMatchingJob()throws Exception{
        var before=evidence(0,"ECU-A","20270102-100000-ab",RoscoSignalObservation.ObservedState.CODE_DIFFERENT);
        var after=evidence(0,"ECU-A","20270102-110000-cd",RoscoSignalObservation.ObservedState.CODE_RECOGNIZED);
        var restored=Legacy5asVerification.Evidence.restore(before.snapshot());
        assertEquals(Legacy5asVerification.Match.COMPARABLE,Legacy5asVerification.compare(restored,after));
        assertEquals(Legacy5asVerification.Match.SAME_SESSION,Legacy5asVerification.compare(before,before));
        assertEquals(Legacy5asVerification.Match.DIFFERENT_JOB,Legacy5asVerification.compare(before,evidence(1,"ECU-A","b",after.state)));
        assertEquals(Legacy5asVerification.Match.DIFFERENT_JOB,Legacy5asVerification.compare(before,evidence(0,"ECU-B","b",after.state)));
        assertEquals(Legacy5asVerification.Match.INCONCLUSIVE,Legacy5asVerification.compare(before,evidence(0,"ECU-A","b",RoscoSignalObservation.ObservedState.UNAVAILABLE)));
        assertEquals(Legacy5asVerification.Match.NO_BASELINE,Legacy5asVerification.compare(null,after));
    }
    @Test public void noPendingOrMalformedBaseline()throws Exception{
        var pending=evidence(0,"ECU","a",RoscoSignalObservation.ObservedState.PENDING);
        try{Legacy5asVerification.Evidence.restore(pending.snapshot());fail("pending baseline");}catch(java.io.IOException expected){}
        try{Legacy5asVerification.Evidence.restore(new byte[]{1,2,3});fail("malformed");}catch(java.io.IOException expected){}
        assertFalse(Legacy5asVerification.validJob("  "));assertFalse(Legacy5asVerification.validJob("a\nb"));
    }
}
