package fr.ecumems.manager.core;

import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TemporaryFolder;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.zip.*;
import static org.junit.Assert.*;

public class SessionArchiveTest {
    @Rule public TemporaryFolder temp=new TemporaryFolder();
    @Test public void archiveContainsOnlyJournalFiles()throws IOException{
        File root=temp.newFolder();
        String name="20261223-104200-aabbccdd";
        File session=new File(root,name);
        assertTrue(session.mkdir());
        for(String file:new String[]{"communication.log","mesures.csv","extra.txt"})
            try(FileOutputStream out=new FileOutputStream(new File(session,file))){out.write(file.getBytes(StandardCharsets.UTF_8));}
        assertEquals(Collections.singletonList(name),SessionArchive.list(root));
        ByteArrayOutputStream out=new ByteArrayOutputStream();
        SessionArchive.write(root,name,out);
        List<String> names=new ArrayList<>();
        try(ZipInputStream zip=new ZipInputStream(new ByteArrayInputStream(out.toByteArray()))){
            ZipEntry entry;
            while((entry=zip.getNextEntry())!=null){names.add(entry.getName());zip.closeEntry();}
        }
        assertEquals(Arrays.asList("communication.log","mesures.csv"),names);
    }
    @Test public void named5asSnapshotExportedWithoutExtraFiles()throws IOException{
        File root=temp.newFolder();String name;
        try(SessionJournal journal=new SessionJournal(root,"LUCAS_5AS")){
            name=journal.directory().getName();
            Lucas5AsConfiguration first=Lucas5AsConfiguration.readVerified(field->0);
            Lucas5AsConfiguration second=Lucas5AsConfiguration.readVerified(field->128);
            assertTrue(journal.save5asSettings(first));
            assertTrue(journal.save5asSettings(second));
            try(FileOutputStream extra=new FileOutputStream(new File(journal.directory(),"extra.txt"))){extra.write(1);}
        }
        ByteArrayOutputStream out=new ByteArrayOutputStream();SessionArchive.write(root,name,out);
        List<String> names=new ArrayList<>();String config=null;
        try(ZipInputStream zip=new ZipInputStream(new ByteArrayInputStream(out.toByteArray()))){
            ZipEntry entry;
            while((entry=zip.getNextEntry())!=null){
                names.add(entry.getName());
                if(entry.getName().equals("configuration-5as.json")){
                    ByteArrayOutputStream bytes=new ByteArrayOutputStream();byte[] buffer=new byte[128];int n;
                    while((n=zip.read(buffer))!=-1)bytes.write(buffer,0,n);
                    config=new String(bytes.toByteArray(),StandardCharsets.UTF_8);
                }
                zip.closeEntry();
            }
        }
        assertEquals(Arrays.asList("communication.log","mesures.csv","configuration-5as.json",SessionReport.FILE),names);
        assertNotNull(config);assertTrue(config.contains("\"ledPatternArmed\":128"));assertFalse(config.contains("registeredRemoteCount"));
    }
    @Test public void reportIncludesLatestActualDataAndIsExported()throws IOException{
        File root=temp.newFolder();String name;
        try(SessionJournal journal=new SessionJournal(root,"MEMS_19")){
            name=journal.directory().getName();
            journal.identity("ECU test");journal.diagnostic(1000,"DTC 0 : reçu");
            Map<String,Double> values=new LinkedHashMap<>();values.put("rpm",800.0);values.put("coolant_c",80.0);journal.sample("MEMS_19",1000,values);
            values.clear();values.put("rpm",810.0);journal.sample("MEMS_19",2000,values);
            journal.outcome("Commande non confirmée");journal.ending("Arrêt demandé");
        }
        String report=SessionReport.read(root,name);
        assertTrue(report.contains("ECU test"));assertTrue(report.contains("DTC 0 : reçu"));
        assertTrue(report.contains("Régime (tr/min) : 810"));assertFalse(report.contains("Liquide de refroidissement"));
        assertTrue(report.contains("Commande non confirmée"));assertTrue(report.contains("Arrêt demandé"));
        assertTrue(report.contains("pas un certificat"));
        ByteArrayOutputStream out=new ByteArrayOutputStream();SessionArchive.write(root,name,out);
        List<String> names=new ArrayList<>();
        try(ZipInputStream zip=new ZipInputStream(new ByteArrayInputStream(out.toByteArray()))){
            ZipEntry entry;while((entry=zip.getNextEntry())!=null){names.add(entry.getName());zip.closeEntry();}
        }
        assertEquals(Arrays.asList("communication.log","mesures.csv",SessionReport.FILE),names);
    }
    @Test(expected=IOException.class) public void reportRejectsTraversal()throws IOException{
        SessionReport.read(temp.newFolder(),"../other");
    }
    @Test(expected=IOException.class) public void rejectsTraversal()throws IOException{
        SessionArchive.write(temp.newFolder(),"../other",new ByteArrayOutputStream());
    }
    @Test(expected=IOException.class) public void rejectsIncompleteSession()throws IOException{
        File root=temp.newFolder();assertTrue(new File(root,"20261223-104200-aabbccdd").mkdir());
        SessionArchive.write(root,"20261223-104200-aabbccdd",new ByteArrayOutputStream());
    }
}
