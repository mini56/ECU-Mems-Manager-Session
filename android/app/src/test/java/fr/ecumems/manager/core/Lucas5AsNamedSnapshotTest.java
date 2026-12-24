package fr.ecumems.manager.core;
import org.junit.Test;
import java.io.IOException;
import static org.junit.Assert.*;
public class Lucas5AsNamedSnapshotTest {
    private final Lucas5AsNamedSettings original=new Lucas5AsNamedSettings(true,false,true,false,17,255);
    @Test public void acceptsExternalNamedDocument()throws IOException{
        assertTrue(original.same(Lucas5AsNamedSnapshot.readDocument(new java.io.ByteArrayInputStream(
            original.snapshot().getBytes(java.nio.charset.StandardCharsets.UTF_8)))));
    }
    @Test(expected=IOException.class) public void rejectsOversizeDocument()throws IOException{
        Lucas5AsNamedSnapshot.readDocument(new java.io.ByteArrayInputStream(new byte[4097]));
    }
    @Test(expected=IOException.class) public void rejectsRawDocument()throws IOException{
        Lucas5AsNamedSnapshot.readDocument(new java.io.ByteArrayInputStream(new byte[]{1,2,3,4}));
    }
    @Test public void acceptsNamedRoundTripAndReorderedRoot()throws IOException{
        assertTrue(original.same(Lucas5AsNamedSnapshot.parse(original.snapshot())));
        String fields=original.snapshot().substring(original.snapshot().indexOf("{\"flashHazards"),original.snapshot().lastIndexOf('}'));
        assertTrue(original.same(Lucas5AsNamedSnapshot.parse("{\"settings\":"+fields+", \"schema\":1, \"format\":\"lucas5as-named-settings\"}")));
    }
    @Test(expected=IOException.class) public void rejectsUnknownFields()throws IOException{
        Lucas5AsNamedSnapshot.parse(original.snapshot().replace("\"ledPatternArmed\":255","\"ledPatternArmed\":255,\"extra\":1"));
    }
    @Test(expected=IOException.class) public void rejectsDuplicate()throws IOException{
        Lucas5AsNamedSnapshot.parse(original.snapshot().replace("\"ledPatternArmed\":255","\"ledPatternArmed\":255,\"ledPatternArmed\":0"));
    }
    @Test(expected=IOException.class) public void rejectsOutOfRange()throws IOException{
        Lucas5AsNamedSnapshot.parse(original.snapshot().replace("\"ledPatternArmed\":255","\"ledPatternArmed\":256"));
    }
    @Test(expected=IOException.class) public void rejectsWrongBooleanType()throws IOException{
        Lucas5AsNamedSnapshot.parse(original.snapshot().replace("\"flashHazardsOnAlarm\":true","\"flashHazardsOnAlarm\":1"));
    }
}
