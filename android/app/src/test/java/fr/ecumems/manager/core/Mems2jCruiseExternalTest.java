package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jCruiseExternalTest{
    @Test public void reportNoCommand(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.CRUISE_EXTERNAL,0,0xaa,100,1100);
        assertTrue(q.valid());Mems2jWorkshop.Result r=Mems2jWorkshop.run(q,(a,b,c,d)->{throw new AssertionError("Unexpected ECU request");},()->false);
        assertFalse(r.attempted);assertTrue(r.description().contains("dans la plage"));assertTrue(r.description().contains("aucun forçage ECU AA"));
        assertFalse(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.CRUISE_EXTERNAL,0,0xa1,100,1100).valid());
    }
}
