package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jSchedulerMenuTest {
    @Test public void menuOrderAndTargets(){
        Mems2jSchedulerMenu[] menu=Mems2jSchedulerMenu.values();
        assertArrayEquals(new int[]{4,13,17,0,1,8,9,6,12,10},java.util.Arrays.stream(menu).mapToInt(m->m.desktopIndex).toArray());
        assertEquals(5,java.util.Arrays.stream(menu).filter(m->m.kIndex>=0).count());
        assertEquals(Mems2jWorkshop.Action.IDLE_B5,Mems2jSchedulerMenu.THROTTLE_STOP.direct);
        assertEquals(Mems2jWorkshop.Action.CURRENT_TEST,Mems2jSchedulerMenu.PUMP_CURRENT.direct);
        assertEquals(menu.length,Mems2jSchedulerMenu.labels().length);
    }
}
