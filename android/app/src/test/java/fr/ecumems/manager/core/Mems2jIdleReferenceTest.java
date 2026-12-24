package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jIdleReferenceTest{
    @Test public void initial(){
        int n=Mems2jVehicleReferences.encode(0,0);
        assertTrue(Mems2jVehicleReferences.initialPosition(n,30,true).contains("dans la plage"));
        assertTrue(Mems2jVehicleReferences.initialPosition(n,29,true).contains("hors plage"));
        assertTrue(Mems2jVehicleReferences.initialPosition(n,30,false).contains("non concluante"));
        assertTrue(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_STEPPER,n,50).valid());
        assertFalse(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_STEPPER,n,25).valid());
    }
    @Test public void nominalBand(){
        int n=Mems2jVehicleReferences.encode(1,1);
        assertEquals(-1,Mems2jVehicleReferences.stopPosition(n,39));
        assertEquals(0,Mems2jVehicleReferences.stopPosition(n,40));
        assertEquals(0,Mems2jVehicleReferences.stopPosition(n,60));
        assertEquals(1,Mems2jVehicleReferences.stopPosition(n,61));
        assertFalse(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_B5,Mems2jVehicleReferences.encode(2,0),0).valid());
    }
}
