package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public final class RoscoInjectionCalculationTest {
    @Test public void exactProfileMetadata(){
        RoscoMode4Map.Map a=RoscoMode4Map.find(false,"AANMP002");
        assertEquals(RoscoMode4Map.Kind.ADDITIVE,a.kind);assertEquals(.002,a.baseScale,0);
        RoscoMode4Map.Map b=RoscoMode4Map.find(false,"ACNMP001");assertTrue(b.increment);assertEquals(0x5e,b.rpm);assertEquals(.001333,b.baseScale,0);
        RoscoMode4Map.Map c=RoscoMode4Map.find(true,"KLQ4V006");assertEquals(.016,c.baseScale,0);assertEquals(0x46,c.rpm);
        assertNull(RoscoMode4Map.find(true,"ACNMP001"));
    }
    @Test public void additiveHighWord(){
        RoscoMode4Map.Map a=RoscoMode4Map.find(false,"AANMP002");
        RoscoInjectionCalculation.Values v=RoscoInjectionCalculation.compute(a,1000,0x1000,1,null,800);
        assertEquals(2.0,v.baseMs,1e-8);assertEquals(((0x1000L*0xc001)>>>16)*.002,v.transientMs,1e-8);assertEquals(v.baseMs+v.transientMs,v.finalMs,1e-8);
    }
    @Test public void asynchronousNotSummedAndBaselineUnknown(){
        RoscoMode4Map.Map a=RoscoMode4Map.find(false,"ACNMP001");
        RoscoInjectionCalculation.Values first=RoscoInjectionCalculation.compute(a,1000,null,5,null,800);
        assertNull(first.transientActive);assertNull(first.transientMs);
        RoscoInjectionCalculation.Values next=RoscoInjectionCalculation.compute(a,1000,500,6,5,800);
        assertEquals(.5,next.transientMs,1e-8);assertEquals(next.baseMs,next.finalMs,1e-8);
        assertEquals(Boolean.FALSE,RoscoInjectionCalculation.active(a,0,6));
    }
    @Test public void conditionalWordStateAndClamp(){
        RoscoMode4Map.Map a=RoscoMode4Map.find(false,"KBE6R003");
        assertEquals(.9,RoscoInjectionCalculation.compute(a,1000,0x7f9c,0x8000,null,800).finalMs,1e-8);
        assertEquals(0,RoscoInjectionCalculation.compute(a,10,0x7f00,0x8000,null,800).finalMs,1e-8);
        assertEquals(1,RoscoInjectionCalculation.compute(a,1000,null,0x0080,null,800).finalMs,1e-8);
    }
    @Test public void schedulerCompensationAndDoubledFallback(){
        RoscoMode4Map.Map a=RoscoMode4Map.find(true,"TBP7F015");
        assertEquals(.7,RoscoInjectionCalculation.compute(a,100,0x7f9c,null,null,800).finalMs,1e-8);
        RoscoMode4Map.Map b=RoscoMode4Map.find(true,"KLQ4V006");
        assertEquals(40,RoscoInjectionCalculation.compute(b,5000,0x8000,null,null,800).finalMs,1e-8);
        assertNull(RoscoInjectionCalculation.compute(b,5000,null,null,null,800));
    }
    @Test public void stoppedOrUnknownRpmOnlyRaw(){
        RoscoMode4Map.Map a=RoscoMode4Map.find(false,"ABEMR002");
        assertNull(RoscoInjectionCalculation.compute(a,1000,null,null,null,0));
        assertNull(RoscoInjectionCalculation.compute(a,1000,null,null,null,null));
        assertEquals(1,RoscoInjectionCalculation.compute(a,1000,null,null,null,800).finalMs,1e-8);
    }
}
