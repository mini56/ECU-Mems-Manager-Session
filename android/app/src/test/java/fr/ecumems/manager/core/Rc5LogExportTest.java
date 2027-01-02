package fr.ecumems.manager.core;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import org.junit.Test;
import static org.junit.Assert.*;
public class Rc5LogExportTest {
    @Test public void familyAndExactBytes()throws Exception{
        File root=Files.createTempDirectory("rc5-logs").toFile();String name="20270102-100000-aabbccdd";
        File dir=new File(root,name);assertTrue(dir.mkdirs());
        byte[] data="123 SESSION SRS_RC5\n456 Test\n".getBytes(StandardCharsets.UTF_8);
        Files.write(new File(dir,"communication.log").toPath(),data);
        ByteArrayOutputStream out=new ByteArrayOutputStream();SessionArchive.LogFingerprint original;
        try(InputStream in=SessionArchive.openFamilyLog(root,name,"SRS_RC5")){original=SessionArchive.transferLog(in,out);}
        assertArrayEquals(data,out.toByteArray());assertEquals(data.length,original.bytes);
        assertTrue(original.same(SessionArchive.transferLog(new ByteArrayInputStream(out.toByteArray()),null)));
        assertFalse(original.same(SessionArchive.transferLog(new ByteArrayInputStream(new byte[]{1}),null)));
        try{SessionArchive.openFamilyLog(root,name,"LUCAS_5AS");fail("Wrong family accepted");}catch(IOException expected){}
        try{SessionArchive.openFamilyLog(root,"../bad","SRS_RC5");fail("Invalid path accepted");}catch(IOException expected){}
    }
}
