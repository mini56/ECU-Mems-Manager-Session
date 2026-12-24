package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Lucas5AsInputsTest {
    @Test public void actualInputsAndMissing(){
        byte[] p=new byte[16];p[0]=16;p[14]=(byte)0x89;p[15]=(byte)0x81;
        assertEquals(11,Lucas5AsInputs.decode(p).size());
        assertTrue(Lucas5AsInputs.decode(p).get("Contact allumage"));
        assertTrue(Lucas5AsInputs.decode(p).get("Porte conducteur"));
        assertTrue(Lucas5AsInputs.decode(p).get("Capteur volumétrique"));
        assertFalse(Lucas5AsInputs.decode(p).get("Barillet serrure"));
        byte[] partial=new byte[15];partial[0]=15;
        assertFalse(Lucas5AsInputs.decode(partial).containsKey("Capteur volumétrique"));
        assertTrue(Lucas5AsInputs.decode(new byte[]{3,0}).isEmpty());
    }
}
