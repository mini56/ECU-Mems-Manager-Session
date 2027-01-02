package fr.ecumems.manager.core;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.*;
import org.junit.Test;
import static org.junit.Assert.*;
public class Lucas5AsPreparationPairTest {
    @Test public void onlyCompleteMatchingPairsAreOffered()throws Exception{
        File root=Files.createTempDirectory("five-pairs").toFile();
        String session="20270102-100000-aabbccdd";File dir=new File(root,session);assertTrue(dir.mkdirs());
        var a=new Lucas5AsNamedSettings(false,true,false,true,1,2);
        var b=new Lucas5AsNamedSettings(true,false,true,true,3,4);
        write(dir,"avant-12345678",a.snapshot());write(dir,"cible-12345678",b.snapshot());
        write(dir,"avant-87654321",a.snapshot());write(dir,"cible-11223344",b.snapshot());
        assertEquals(List.of("12345678"),Lucas5AsNamedSnapshot.listPairs(root,session));
        var pair=Lucas5AsNamedSnapshot.readPair(root,session,"12345678");assertTrue(a.same(pair.original));assertTrue(b.same(pair.target));
        try{Lucas5AsNamedSnapshot.readPair(root,session,"87654321");fail("Incomplete pair accepted");}catch(IOException expected){}
        write(dir,"cible-12345678","broken");
        try{Lucas5AsNamedSnapshot.readPair(root,session,"12345678");fail("Corrupt pair accepted");}catch(IOException expected){}
        try{Lucas5AsNamedSnapshot.readPair(root,session,"../oops");fail("Invalid id accepted");}catch(IOException expected){}
    }
    private static void write(File dir,String name,String value)throws IOException{
        Files.write(new File(dir,"configuration-5as-"+name+".json").toPath(),value.getBytes(StandardCharsets.UTF_8));
    }
}
