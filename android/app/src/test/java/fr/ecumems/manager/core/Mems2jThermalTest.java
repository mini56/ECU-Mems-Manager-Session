package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jThermalTest{
    @Test public void oilWaitStartsOnlyAfterCoolantAndRequiresBoth(){
        Mems2jThermal.Warmup w=new Mems2jThermal.Warmup();
        assertFalse(w.observe(0,840,800,0));assertEquals(-1,w.oilReadAfter);
        assertFalse(w.observe(0,850,870,100));assertEquals(240100,w.oilReadAfter);
        assertFalse(w.observe(0,850,880,240099));assertFalse(w.observe(0,840,880,240100));
        assertTrue(w.observe(0,850,880,240101));
    }
    @Test public void idleChecksCurrentBitsAndSignedError(){
        byte[] f=new byte[28];f[0]=0x61;f[1]=0x19;
        assertEquals("Écart de ralenti dans la plage ±50 tr/min",Mems2jThermal.idleVerdict(0,850,880,f,800,0,0,40,1,-50,0));
        assertEquals("Écart de ralenti hors plage ±50 tr/min",Mems2jThermal.idleVerdict(0,850,880,f,800,0,0,40,1,51,0));
        assertEquals("Conditions du ralenti non réunies",Mems2jThermal.idleVerdict(0,850,880,f,800,0,0x200,40,1,0,0));
        f[12]=4;assertEquals("Défauts thermiques présents ou non qualifiés",Mems2jThermal.idleVerdict(0,850,880,f,800,0,0,40,1,0,0));
    }
}
