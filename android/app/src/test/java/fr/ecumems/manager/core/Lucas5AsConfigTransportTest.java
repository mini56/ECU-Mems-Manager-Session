package fr.ecumems.manager.core;

import org.junit.Test;
import static org.junit.Assert.*;

public class Lucas5AsConfigTransportTest {
    @Test public void documentedSlowWakeBits(){
        int address=0;
        assertFalse(Lucas5AsConfigTransport.slowBitHigh(0));
        assertTrue(Lucas5AsConfigTransport.slowBitHigh(9));
        for(int i=1;i<=8;i++)if(Lucas5AsConfigTransport.slowBitHigh(i))address|=1<<(i-1);
        assertEquals(0x9d,address);
    }
}
