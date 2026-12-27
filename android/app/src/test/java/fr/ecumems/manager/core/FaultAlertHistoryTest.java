package fr.ecumems.manager.core;

import org.junit.Test;
import static org.junit.Assert.*;

public class FaultAlertHistoryTest {
    @Test public void roscoBaselineNewOnlyAndMissingPreservesHistory(){
        FaultAlertHistory h=new FaultAlertHistory();
        assertFalse(h.observeRoscoGroup(0,RoscoDtc.decode(0,1)));
        assertFalse(h.observeRoscoGroup(0,RoscoDtc.decode(0,1)));
        assertTrue(h.observeRoscoGroup(0,RoscoDtc.decode(0,3)));
        assertFalse(h.observeRoscoGroup(0,RoscoDtc.decode(0,null)));
        assertFalse(h.observeRoscoGroup(0,RoscoDtc.decode(0,3)));
        assertFalse(h.observeRoscoGroup(0,RoscoDtc.decode(0,0)));
        assertTrue(h.observeRoscoGroup(0,RoscoDtc.decode(0,1)));
        h.reset();assertFalse(h.observeRoscoGroup(0,RoscoDtc.decode(0,1)));
    }
    private static byte[] twoJ(int length,int faults){
        byte[] p=new byte[length];p[0]=0x61;p[1]=0x19;if(length>4)p[4]=(byte)faults;return p;
    }
    @Test public void twoJInitialBaselinePartialAndRepeat(){
        FaultAlertHistory h=new FaultAlertHistory();
        assertFalse(h.observeKwp2j(twoJ(28,4)));
        assertTrue(h.observeKwp2j(twoJ(28,12)));
        assertFalse(h.observeKwp2j(twoJ(4,0)));
        assertFalse(h.observeKwp2j(twoJ(28,12)));
        assertFalse(h.observeKwp2j(twoJ(28,4)));
        assertTrue(h.observeKwp2j(twoJ(28,12)));
        assertFalse(h.observeKwp2j(new byte[]{0x7f,0x21,0x22}));
    }
    @Test public void twoJOptionalByteNotRetiredByAbsentByte(){
        FaultAlertHistory h=new FaultAlertHistory();
        assertFalse(h.observeKwp2j(twoJ(28,0)));
        byte[] extension=twoJ(29,0);extension[28]=2;
        assertTrue(h.observeKwp2j(extension));
        assertFalse(h.observeKwp2j(twoJ(28,0)));
        assertFalse(h.observeKwp2j(extension));
    }
    @Test public void threeNewCodeRefusalAndPartialPreserveBaseline(){
        FaultAlertHistory h=new FaultAlertHistory();
        byte[] empty={(byte)0x58,0};
        byte[] a={(byte)0x58,0,0x12,0x32,0x61};
        assertFalse(h.observeKwp3(empty));
        assertTrue(h.observeKwp3(a));
        assertFalse(h.observeKwp3(new byte[]{0x58,0,0x12}));
        assertFalse(h.observeKwp3(null));
        assertFalse(h.observeKwp3(a));
        assertFalse(h.observeKwp3(empty));
        assertTrue(h.observeKwp3(a));
        h.reset();assertFalse(h.observeKwp3(a));
    }
}
