package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jVehicleReferencesTest {
    @Test public void exactRanges(){
        assertTrue(Mems2jVehicleReferences.description(0,0).contains("32–48 kPa"));
        assertTrue(Mems2jVehicleReferences.description(0,2).contains("29–44 kPa"));
        assertTrue(Mems2jVehicleReferences.description(1,1).contains("32–42 kPa"));
        assertTrue(Mems2jVehicleReferences.description(1,2).contains("10–55 pas"));
        assertTrue(Mems2jVehicleReferences.description(2,2).contains("nominale 20"));
        assertFalse(Mems2jVehicleReferences.valid(3,0));
        assertFalse(Mems2jVehicleReferences.valid(0,-1));
    }
    @Test public void noExchange(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.REFERENCE_3902,0,2);
        assertTrue(q.valid());
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(q,(a,b,c,d)->{throw new AssertionError("Unexpected ECU exchange");},()->false);
        assertFalse(r.attempted);
        assertFalse(r.uncertain());
        assertTrue(r.description().contains("50 pas"));
    }
}
