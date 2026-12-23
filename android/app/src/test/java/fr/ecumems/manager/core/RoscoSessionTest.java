package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoSessionTest {
    @Test public void slowInitBitsAreStartAddressLsbStop(){
        boolean[] b={false,false,true,true,false,true,false,false,false,true};
        for(int i=0;i<10;i++)assertEquals(b[i],RoscoSession.slowBitHigh(i));
    }
    @Test public void keyAndQuietAreNotHardcodedToCommonKey(){
        assertEquals(0x7C,RoscoSession.complement(0x83));
        assertEquals(0xA5,RoscoSession.complement(0x5A));
        assertEquals(2000,RoscoSession.quietMs(-1));
        assertEquals(5200,RoscoSession.quietMs(0));
        assertEquals(2000,RoscoSession.quietMs(4000));
    }
}
