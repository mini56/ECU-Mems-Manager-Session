package fr.ecumems.manager.core;
import java.util.Arrays;
import java.util.Collections;
import org.junit.Test;
import static org.junit.Assert.*;
public class TextJoinTest {
    @Test public void joinsWithoutChangingDiagnosticText(){
        assertEquals("",TextJoin.join("\n",Collections.emptyList()));
        assertEquals("a",TextJoin.join("\n",Arrays.asList("a")));
        assertEquals("a · b · null",TextJoin.join(" · ",Arrays.asList("a","b",null)));
    }
}
