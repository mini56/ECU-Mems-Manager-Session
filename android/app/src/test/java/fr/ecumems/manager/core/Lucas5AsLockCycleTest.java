package fr.ecumems.manager.core;
import org.junit.Test;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import static org.junit.Assert.*;
public final class Lucas5AsLockCycleTest {
    @Test public void allDesktopMotorPairs(){
        int[][] expected={{0x31,0x21},{0x33,0x23},{0x37,0x27}};
        for(int i=0;i<3;i++){
            Lucas5AsLockCycle cycle=new Lucas5AsLockCycle();List<Integer> tx=new ArrayList<>();
            assertTrue(cycle.begin(Lucas5AsLockCycle.Output.values()[i],tx::add));
            assertFalse(cycle.begin(Lucas5AsLockCycle.Output.LOCK,tx::add));
            assertTrue(cycle.finish(tx::add));assertNull(cycle.possiblyActive());
            assertEquals(Arrays.asList(expected[i][0],expected[i][1]),tx);
        }
    }
    @Test public void failedStartOrStopRetainsOutputForRetry(){
        Lucas5AsLockCycle cycle=new Lucas5AsLockCycle();
        Lucas5AsLockCycle.Send fail=cmd->{throw new IOException("USB");};
        assertFalse(cycle.begin(Lucas5AsLockCycle.Output.SUPERLOCK,fail));assertEquals(Lucas5AsLockCycle.Output.SUPERLOCK,cycle.possiblyActive());
        assertFalse(cycle.finish(fail));assertEquals(Lucas5AsLockCycle.Output.SUPERLOCK,cycle.possiblyActive());
        List<Integer> tx=new ArrayList<>();assertTrue(cycle.finish(tx::add));assertEquals(Arrays.asList(0x27),tx);assertNull(cycle.possiblyActive());
    }
}
