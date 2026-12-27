package fr.ecumems.manager.core;

import org.junit.Test;
import java.io.*;
import java.nio.charset.StandardCharsets;
import static org.junit.Assert.*;

public class CommunicationTextTest {
    private static CommunicationText.Source text(String value){return ()->new ByteArrayInputStream(value.getBytes(StandardCharsets.UTF_8));}
    @Test public void opensUtf8WithoutChangingContent()throws Exception{
        String raw="TX 81\r\nRX 01\nTempérature\t20 °C";
        CommunicationText.Page page=CommunicationText.read(text(raw),0);
        assertEquals(raw,page.text);assertEquals(raw.length(),page.end);assertFalse(page.more);
    }
    @Test public void pagesAcrossUnicodeBoundaryWithoutLoss()throws Exception{
        StringBuilder builder=new StringBuilder();
        for(int i=0;i<32767;i++)builder.append('x');
        builder.append("\ud83d\ude80").append("fin");
        String raw=builder.toString();
        CommunicationText.Page first=CommunicationText.read(text(raw),0);
        CommunicationText.Page second=CommunicationText.read(text(raw),first.end);
        assertTrue(first.more);assertFalse(second.more);assertEquals(raw,first.text+second.text);
        assertEquals(raw.length(),second.end);
    }
    @Test(expected=IOException.class) public void rejectsBinary()throws Exception{
        CommunicationText.read(()->new ByteArrayInputStream(new byte[]{1,2,3}),0);
    }
    @Test(expected=IOException.class) public void rejectsInvalidUtf8()throws Exception{
        CommunicationText.read(()->new ByteArrayInputStream(new byte[]{(byte)0xc3,0x28}),0);
    }
    @Test(expected=IOException.class) public void rejectsObsoleteOffset()throws Exception{
        CommunicationText.read(text("test"),8);
    }
    @Test public void emptyJournalIsNotAFailure()throws Exception{
        CommunicationText.Page page=CommunicationText.read(text(""),0);
        assertEquals("",page.text);assertFalse(page.more);
    }
    @Test(expected=IOException.class) public void rejectsTraversal()throws Exception{
        CommunicationText.openSession(new File("."),"../journal");
    }
}
