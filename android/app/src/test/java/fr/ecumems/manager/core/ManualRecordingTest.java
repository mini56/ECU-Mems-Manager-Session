package fr.ecumems.manager.core;
import org.junit.Test;
import org.junit.Rule;
import org.junit.rules.TemporaryFolder;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.*;
import java.util.zip.*;
import static org.junit.Assert.*;

public class ManualRecordingTest{
    @Rule public TemporaryFolder tmp=new TemporaryFolder();
    @Test public void capturesOnlySelectedIntervalAndExports()throws Exception{
        SessionJournal journal=new SessionJournal(tmp.newFolder(),"MEMS_19");
        Map<String,Double> values=Collections.singletonMap("rpm",875d);
        journal.sample("MEMS_19",1L,values);
        File first=journal.recording().start();long t=System.currentTimeMillis()+1;
        journal.sample("MEMS_19",t,values);journal.recording().requestStop();journal.sample("MEMS_19",t+1,values);
        assertEquals(first,journal.recording().stop());
        journal.sample("MEMS_19",t+2,values);
        File second=journal.recording().start();long t2=System.currentTimeMillis()+1;
        journal.sample("MEMS_19",t2,values);
        journal.close();
        assertFalse(journal.recording().active());
        String content=new String(Files.readAllBytes(first.toPath()),StandardCharsets.UTF_8);
        assertEquals("date_ms;famille;mesure;valeur\n"+t+";MEMS_19;rpm;875.0\n",content.replace("\r\n","\n"));
        assertTrue(new String(Files.readAllBytes(second.toPath()),StandardCharsets.UTF_8).contains(t2+";MEMS_19;rpm;875.0"));
        try{journal.recording().start();fail("closed recording");}catch(IOException expected){}
        File capture=CaptureFiles.newFile(journal.directory(),false);assertTrue(capture.createNewFile());
        ByteArrayOutputStream data=new ByteArrayOutputStream();SessionArchive.write(journal.directory().getParentFile(),journal.directory().getName(),data);
        Set<String> names=new HashSet<>();try(ZipInputStream zip=new ZipInputStream(new ByteArrayInputStream(data.toByteArray()))){ZipEntry e;while((e=zip.getNextEntry())!=null)names.add(e.getName());}
        assertTrue(names.contains(first.getName()));assertTrue(names.contains(second.getName()));assertTrue(names.contains(capture.getName()));assertTrue(names.contains("mesures.csv"));assertTrue(names.contains("communication.log"));
    }
}
