package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Rc5ClearTest {
    @Test public void actualClearAckThenRead(){
        int[] reads={0},clears={0};
        Rc5Clear.Result r=Rc5Clear.run(new Rc5Clear.Transport(){
            public Rc5Diagnostic.Report read(){reads[0]++;return Rc5Diagnostic.decode(Hex.bytes(0xc2,0x33,0x0a),null,2);}
            public byte[] clear(){clears[0]++;return Hex.bytes(0xc2,0xc3,0x7a);}
        },()->false);
        assertEquals(2,reads[0]);assertEquals(1,clears[0]);assertTrue(r.acknowledged);assertFalse(r.uncertain());
    }
}
