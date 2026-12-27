package fr.ecumems.manager.core;

import org.junit.Test;
import java.io.IOException;
import static org.junit.Assert.*;

public class CableDiagnosticTest {
    private static final class Port implements SerialLink{
        int config,close;boolean fail;
        @Override public void configure(int baud,Parity parity)throws IOException{
            config++;assertEquals(9600,baud);assertEquals(Parity.NONE,parity);
            if(fail)throw new IOException("configure failed");
        }
        @Override public void setBreak(boolean active){fail("Unexpected break");}
        @Override public void write(byte[] data,int timeout){fail("Unexpected write");}
        @Override public int read(byte[] data,int timeout){fail("Unexpected read");return 0;}
        @Override public void close(){close++;}
    }
    @Test public void opensNoDialogueAndCloses()throws Exception{
        Port port=new Port();CableDiagnostic.probe(port);assertEquals(1,port.config);assertEquals(1,port.close);
    }
    @Test public void closesEvenOnConfigurationFailure()throws Exception{
        Port port=new Port();port.fail=true;
        try{CableDiagnostic.probe(port);fail("Expected IOException");}catch(IOException expected){assertEquals(1,port.close);}
    }
    @Test public void usesWindowsChipIdentifiersWithoutRestrictingOthers(){
        assertEquals("CH340",CableDiagnostic.chipName(0x1a86,0x7523,"driver"));
        assertEquals("FTDI FT232",CableDiagnostic.chipName(0x0403,0x6001,"driver"));
        assertEquals("driver",CableDiagnostic.chipName(0x1234,0xabcd,"driver"));
    }
}
