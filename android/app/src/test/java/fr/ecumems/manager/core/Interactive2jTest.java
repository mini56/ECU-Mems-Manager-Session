package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Interactive2jTest {
    @Test public void acceptsReadAndExperimentalWithNoFirmware(){
        assertEquals(Interactive2j.Kind.READ,new Interactive2j.Request(Interactive2j.parse("21 09"),false,0).kind);
        assertEquals(Interactive2j.Kind.EXPERIMENTAL,new Interactive2j.Request(Interactive2j.parse("35 42"),false,0).kind);
        assertEquals(Interactive2j.Kind.RAM,new Interactive2j.Request(Interactive2j.parse("23 00 01 00 02"),false,0).kind);
    }
    @Test public void malformedKnownCommandsNotTreatedAsExperimental(){
        assertNull(Interactive2j.classify(Interactive2j.parse("30 A1 FF 00")));
        assertNull(Interactive2j.classify(Interactive2j.parse("23 00 FF FF 02")));
        assertNull(Interactive2j.classify(Interactive2j.parse("23 00 01 00 00")));
        try{new Interactive2j.Request(Interactive2j.parse("30 A1 FF"),false,0);fail();}catch(IllegalArgumentException expected){}
        try{new Interactive2j.Request(Interactive2j.parse("31 C1 03"),true,4);fail();}catch(IllegalArgumentException expected){}
    }
    @Test public void checksCorrelation(){
        byte[] c=Interactive2j.parse("21 09"),p=Interactive2j.readPrefix(c);
        assertEquals(Interactive2j.Status.POSITIVE,Interactive2j.status(Hex.bytes(0x61,0x09,0,1),c,p));
        assertEquals(Interactive2j.Status.UNCLASSIFIED,Interactive2j.status(Hex.bytes(0x61,0x08,0),c,p));
        assertEquals(Interactive2j.Status.NEGATIVE,Interactive2j.status(Hex.bytes(0x7f,0x21,0x12),c,p));
        byte[] ram=Interactive2j.parse("23 00 01 00 02");
        assertEquals(Interactive2j.Status.UNCLASSIFIED,Interactive2j.status(Hex.bytes(0x63,0),ram,Interactive2j.readPrefix(ram)));
        assertEquals(Interactive2j.Status.POSITIVE,Interactive2j.status(Hex.bytes(0x63,0,1),ram,Interactive2j.readPrefix(ram)));
    }
}
