package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems3FaultClearTest {
    @Test public void readClearRead(){
        int[] step={0};Mems3FaultClear.Result r=Mems3FaultClear.run((cmd,expected,timeout)->{
            switch(step[0]++){
                case 0:assertArrayEquals(Hex.bytes(0x18,0,0,0),cmd);return Hex.bytes(0x58,0,0x12,0x32,0x20);
                case 1:assertArrayEquals(Hex.bytes(0x14,0,0),cmd);return Hex.bytes(0x54,0,0);
                default:assertArrayEquals(Hex.bytes(0x18,0,0,0),cmd);return Hex.bytes(0x58,0);
            }
        },()->false);
        assertEquals(3,step[0]);assertTrue(r.acknowledged);assertFalse(r.uncertain());
    }
    @Test public void refusalNeverRepeats(){
        int[] step={0};Mems3FaultClear.Result r=Mems3FaultClear.run((cmd,expected,timeout)->step[0]++==0?Hex.bytes(0x58,0):Hex.bytes(0x7f,0x14,0x22),()->false);
        assertTrue(r.refused);assertEquals(2,step[0]);assertFalse(r.uncertain());
        assertFalse(Mems3FaultClear.complete(Hex.bytes(0x58,0,0x12)));
    }
}
