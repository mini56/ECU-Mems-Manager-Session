package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Lucas5AsStatusSampleTest {
    @Test public void decodesActualLevelsAndMissingFields(){
        byte[] response=new byte[16];response[0]=16;response[14]=(byte)0x89;response[15]=1;
        Lucas5AsStatusSample sample=new Lucas5AsStatusSample(response,1234);
        assertEquals(1234,sample.receivedAtMs);assertEquals(15,sample.values().size());
        assertEquals(1,sample.values().get("5as_ignition_input"),0);
        assertEquals(1,sample.values().get("5as_bonnet_input"),0);
        assertEquals(0,sample.values().get("5as_lock_barrel_input"),0);
        byte[] shortResponse={2,(byte)128};Lucas5AsStatusSample partial=new Lucas5AsStatusSample(shortResponse,1235);
        assertEquals(1,partial.values().size());assertEquals(1,partial.values().get("5as_bonnet_legacy_bit7"),0);
        assertFalse(partial.values().containsKey("5as_bonnet_input"));
    }
}
