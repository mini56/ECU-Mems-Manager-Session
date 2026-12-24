package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jSubsystemTest{
    @Test public void allTwelveMapped(){
        assertEquals(12,Mems2jSubsystem.LABELS.length);
        for(int i=0;i<12;i++){
            int n=(Mems2jSubsystem.kIndex(i)>=0?1:0)+(Mems2jSubsystem.warmIndex(i)!=-1?1:0)+(Mems2jSubsystem.direct(i)!=null?1:0);
            assertEquals(1,n);
        }
        assertEquals(4,Mems2jSubsystem.warmIndex(11));assertEquals(3,Mems2jSubsystem.kIndex(6));assertEquals(Mems2jWorkshop.Action.CAM_CHECK,Mems2jSubsystem.direct(9));
    }
}
