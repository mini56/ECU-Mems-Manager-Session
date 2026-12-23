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
    @Test(expected=IOException.class) public void rejectsTraversal()throws IOException{
        SessionArchive.write(temp.newFolder(),"../other",new ByteArrayOutputStream());
    }
    @Test(expected=IOException.class) public void rejectsIncompleteSession()throws IOException{
        File root=temp.newFolder();assertTrue(new File(root,"20261223-104200-aabbccdd").mkdir());
        SessionArchive.write(root,"20261223-104200-aabbccdd",new ByteArrayOutputStream());
    }
}
