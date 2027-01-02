package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Lucas5AsRecoveryTest {
    private Lucas5AsNamedSettings s(boolean hazards,int led){return new Lucas5AsNamedSettings(hazards,false,false,false,led,10);}
    @Test public void allRecoveryStates(){
        Lucas5AsNamedSettings a=s(false,10),b=s(true,20);
        assertEquals(Lucas5AsRecovery.State.UNAVAILABLE,Lucas5AsRecovery.classify(a,b,null));
        assertEquals(Lucas5AsRecovery.State.ORIGINAL,Lucas5AsRecovery.classify(a,b,a));
        assertEquals(Lucas5AsRecovery.State.TARGET,Lucas5AsRecovery.classify(a,b,b));
        assertEquals(Lucas5AsRecovery.State.MIXED,Lucas5AsRecovery.classify(a,b,s(true,10)));
        assertEquals(Lucas5AsRecovery.State.UNEXPECTED,Lucas5AsRecovery.classify(a,b,s(true,15)));
        assertEquals(Lucas5AsRecovery.State.IDENTICAL_REFERENCES,Lucas5AsRecovery.classify(a,a,a));
        assertEquals(Lucas5AsRecovery.State.UNEXPECTED,Lucas5AsRecovery.classify(a,a,b));
    }
    @Test public void rowsContainOnlySixNamedValues(){
        String[][] rows=Lucas5AsRecovery.rows(s(false,10),s(true,20),s(true,10));
        assertEquals(6,rows.length);
        assertArrayEquals(new String[]{"0","1","1"},rows[0]);
        assertArrayEquals(new String[]{"10","20","10"},rows[4]);
        assertEquals(0,Lucas5AsRecovery.rows(null,null,null).length);
    }
}
