package fr.ecumems.manager.core;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import org.junit.Test;
import static org.junit.Assert.*;
public class Lucas5AsLogExportTest {
    @Test public void familyExactBytesAndDigest()throws Exception{
        File root=Files.createTempDirectory("fiveas-logs").toFile();
        String name="20270102-100000-aabbccdd";
        File dir=new File(root,name);assertTrue(dir.mkdirs());
        byte[] data="123 SESSION LUCAS_5AS\n456 Test\n".getBytes(StandardCharsets.UTF_8);
        Files.write(new File(dir,"communication.log").toPath(),data);
        assertTrue(SessionArchive.listFamily(root,"LUCAS_5AS").contains(name));
        assertFalse(SessionArchive.listFamily(root,"SRS_RC5").contains(name));
        ByteArrayOutputStream out=new ByteArrayOutputStream();
        SessionArchive.LogFingerprint original;
        try(InputStream in=SessionArchive.openFamilyLog(root,name,"LUCAS_5AS")){
            original=SessionArchive.transferLog(in,out);
        }
        assertArrayEquals(data,out.toByteArray());assertEquals(data.length,original.bytes);
        assertTrue(original.same(SessionArchive.transferLog(new ByteArrayInputStream(out.toByteArray()),null)));
        assertFalse(original.same(SessionArchive.transferLog(new ByteArrayInputStream(new byte[]{1}),null)));
        try{SessionArchive.openFamilyLog(root,name,"SRS_RC5");fail("Wrong family accepted");}catch(IOException expected){}
        try{SessionArchive.openFamilyLog(root,"../bad","LUCAS_5AS");fail("Invalid path accepted");}catch(IOException expected){}
    }
}
