package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public final class Lucas5AsPlipMonitorTest {
    private static Lucas5AsStatusSample sample(int length,int... values){
        byte[] p=new byte[length];p[0]=(byte)length;
        for(int i=0;i<values.length&&16+i<length;i++)p[16+i]=(byte)values[i];
        return new Lucas5AsStatusSample(p,1234);
    }
    @Test public void zeroIsPresentAndMissingIsNotZero(){
        Lucas5AsStatusSample s=sample(18,0,255);
        assertEquals(0,s.values().get(Lucas5AsStatusSample.plipKey(1)),0);
        assertEquals(255,s.values().get(Lucas5AsStatusSample.plipKey(2)),0);
        assertFalse(s.values().containsKey(Lucas5AsStatusSample.plipKey(3)));
        Lucas5AsPlipMonitor monitor=new Lucas5AsPlipMonitor();monitor.observe(s);
        assertEquals(Integer.valueOf(0),monitor.raw(1));assertNull(monitor.raw(3));assertEquals(0,monitor.changes(1));
    }
    @Test public void onlyAdjacentAvailableChangesCount(){
        Lucas5AsPlipMonitor m=new Lucas5AsPlipMonitor();
        m.observe(sample(20,1,2,3,4));m.observe(sample(20,2,2,4,4));
        assertEquals(1,m.changes(1));assertEquals(0,m.changes(2));assertEquals(1,m.changes(3));assertEquals(3,m.lastChanged());
        m.observe(sample(16));m.observe(sample(20,5,6,7,8));
        assertEquals(1,m.changes(1));assertEquals(1,m.changes(3));assertEquals(Integer.valueOf(5),m.raw(1));
    }
    @Test public void resetOnlyLocalMonitor(){
        Lucas5AsStatusSample s=sample(20,0,0,0,255);Lucas5AsPlipMonitor m=new Lucas5AsPlipMonitor();
        m.observe(s);m.observe(sample(20,1,2,3,4));m.reset();
        assertNull(m.raw(4));assertEquals(0,m.changes(4));assertEquals(-1,m.lastChanged());
        assertEquals(255,s.values().get(Lucas5AsStatusSample.plipKey(4)),0);
    }
}
