package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jCurrentTest{
    @Test public void differentialAtMilliampBoundaries(){
        assertEquals(1234,Mems2jCurrent.parse("1,234"));
        assertTrue(Mems2jCurrent.description(0,0xa1,2000,3000).contains("dans la plage"));
        assertTrue(Mems2jCurrent.description(0,0xa1,2000,2999).contains("hors plage"));
        assertTrue(Mems2jCurrent.description(0,0xa1,2000,1000).contains("insuffisantes"));
    }
    @Test public void noReferenceInventedForUnestablishedEquipment(){
        assertNull(Mems2jCurrent.reference(2,0xa6));assertNull(Mems2jCurrent.reference(0,0xa9));assertNull(Mems2jCurrent.reference(3,0xa1));
        assertArrayEquals(new int[]{500,5000},Mems2jCurrent.reference(1,0xa9));
    }
    @Test public void reportDoesNotSendEcuCommands(){
        Mems2jWorkshop.Request note=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.CURRENT_REPORT,0,0xa1,2000,3000);
        Mems2jWorkshop.Result result=Mems2jWorkshop.run(note,(cmd,expected,timeout,pending)->{fail("Unexpected ECU command");return null;},()->false);
        assertTrue(result.description().contains("dans la plage"));assertFalse(result.attempted);
    }
    @Test(expected=IllegalArgumentException.class)public void excessiveReferencePrecisionRejected(){Mems2jCurrent.parse("1.2345");}
}
