package fr.ecumems.manager.core;

import java.io.*;
import java.util.Arrays;
import org.junit.Test;
import static org.junit.Assert.*;

public class Lucas5AsImageImportTest {
    private byte[] sample(){
        byte[] file=new byte[256];Arrays.fill(file,(byte)0x55);
        file[0x36]=(byte)0xfe;file[0x38]=4;file[0x3e]=1;file[0x89]=35;file[0x90]=(byte)201;
        return file;
    }
    private Lucas5AsNamedSettings read(byte[] b)throws IOException{return Lucas5AsImageImport.read(new ByteArrayInputStream(b),true);}
    @Test public void decodesOnlyNamedSettingsAndRoundTripsJson()throws Exception{
        byte[] b=sample();byte[] before=b.clone();
        Lucas5AsNamedSettings result=read(b);
        assertFalse(result.flashHazards);assertTrue(result.lowBatteryLed);assertFalse(result.lowBatteryDoublePress);
        assertTrue(result.bonnetGroundedWhenOpen);assertEquals(35,result.disarmedPattern);assertEquals(201,result.armedPattern);
        assertTrue(result.same(Lucas5AsNamedSnapshot.parse(result.snapshot())));
        assertArrayEquals(before,b);
        for(int i=0;i<b.length;i++)if(i!=0x36&&i!=0x38&&i!=0x3e&&i!=0x89&&i!=0x90)b[i]^=0x5a;
        assertTrue(result.same(read(b)));
    }
    @Test public void rejectsUnknownSourceLengthAndErasedImages()throws Exception{
        byte[] erased=new byte[256];Arrays.fill(erased,(byte)255);
        for(byte[] b:new byte[][]{new byte[0],new byte[255],new byte[256],erased,new byte[257]}){
            try{read(b);fail("Invalid image accepted");}catch(IOException expected){}
        }
        try{Lucas5AsImageImport.read(new ByteArrayInputStream(sample()),false);fail("Unconfirmed provenance accepted");}catch(IOException expected){}
        try{Lucas5AsImageImport.read(null,true);fail("Null input accepted");}catch(IOException expected){}
    }
    @Test public void readIsBoundedEvenForOversizedInput()throws Exception{
        final int[] reads={0};
        InputStream large=new InputStream(){public int read(){reads[0]++;return 0x55;}};
        try{Lucas5AsImageImport.read(large,true);fail("Oversized image accepted");}catch(IOException expected){}
        assertEquals(257,reads[0]);
    }
}
