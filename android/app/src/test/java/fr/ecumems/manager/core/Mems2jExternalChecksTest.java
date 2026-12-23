package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jExternalChecksTest{
    @Test public void actualExternalThresholdsAndMissingValue(){
        assertEquals(Mems2jExternalChecks.State.PASS,Mems2jExternalChecks.entry(1,3,"11,7").state);
        assertEquals(Mems2jExternalChecks.State.FAULT,Mems2jExternalChecks.entry(1,3,"11.699").state);
        assertEquals(Mems2jExternalChecks.State.PASS,Mems2jExternalChecks.entry(3,3,"10").state);
        assertEquals(Mems2jExternalChecks.State.FAULT,Mems2jExternalChecks.entry(3,3,"9.999").state);
        assertNull(Mems2jExternalChecks.entry(1,0,"").minimum);
    }
    @Test(expected=IllegalArgumentException.class) public void negativeResistanceRejected(){Mems2jExternalChecks.entry(3,3,"-1");}
    @Test(expected=IllegalArgumentException.class) public void nonfiniteValueRejected(){Mems2jExternalChecks.entry(1,3,"NaN");}
    @Test public void reportDoesNotSendAnyEcuRequest(){
        Mems2jExternalChecks.Entry[] entries={Mems2jExternalChecks.entry(0,0,""),Mems2jExternalChecks.entry(1,3,"11.7"),Mems2jExternalChecks.entry(2,2,""),Mems2jExternalChecks.entry(3,0,"")};
        Mems2jWorkshop.Request request=new Mems2jWorkshop.Request(new Mems2jExternalChecks.Report("MAP",entries));
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(request,(cmd,expected,timeout,pending)->{throw new AssertionError("Unexpected ECU request");},()->false);
        assertFalse(r.attempted);assertTrue(r.detail.contains("2/4"));assertTrue(r.detail.contains("aucune mesure ECU"));
    }
}
