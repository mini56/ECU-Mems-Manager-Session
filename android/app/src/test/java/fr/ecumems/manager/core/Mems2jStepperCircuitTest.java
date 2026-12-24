package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jStepperCircuitTest{
    @Test public void reportNoTolerance(){
        Mems2jStepperCircuit.Report p=new Mems2jStepperCircuit.Report("11,5",1);assertEquals(11.5,p.supply,0.0);assertTrue(p.description().contains("tolérance non documentée"));
        assertNull(new Mems2jStepperCircuit.Report("",0).supply);
    }
    @Test public void noExchange(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(new Mems2jStepperCircuit.Report("12",2));Mems2jWorkshop.Result r=Mems2jWorkshop.run(q,(a,b,c,d)->{throw new AssertionError("Unexpected ECU request");},()->false);
        assertFalse(r.attempted);assertTrue(r.description().contains("Anomalie de continuité"));
    }
}
