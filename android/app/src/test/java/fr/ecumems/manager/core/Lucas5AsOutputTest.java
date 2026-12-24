package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Lucas5AsOutputTest {
    @Test public void documentedPairsOnly(){
        assertEquals(3,Lucas5AsOutput.values().length);
        assertArrayEquals(Hex.bytes(0x38),Lucas5AsOutput.HORN.start());
        assertArrayEquals(Hex.bytes(0x28),Lucas5AsOutput.HORN.stop());
        assertArrayEquals(Hex.bytes(0x39),Lucas5AsOutput.LED.start());
        assertArrayEquals(Hex.bytes(0x29),Lucas5AsOutput.LED.stop());
        assertArrayEquals(Hex.bytes(0x3d),Lucas5AsOutput.HAZARDS.start());
        assertArrayEquals(Hex.bytes(0x2d),Lucas5AsOutput.HAZARDS.stop());
    }
}
