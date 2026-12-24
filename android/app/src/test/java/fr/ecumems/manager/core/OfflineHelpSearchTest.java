package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.Arrays;
import static org.junit.Assert.*;

public class OfflineHelpSearchTest {
    private final OfflineHelpSearch.Entry a=new OfflineHelpSearch.Entry("Connexion USB","Mesure et déconnexion","");
    private final OfflineHelpSearch.Entry b=new OfflineHelpSearch.Entry("Déconnexion USB","Débrancher le câble","");
    private final OfflineHelpSearch.Entry c=new OfflineHelpSearch.Entry("Référence 5AS","Comparaison nommée","named settings");
    @Test public void accentInsensitiveAndTitleFirst(){
        assertEquals(Arrays.asList(b,a),OfflineHelpSearch.find(Arrays.asList(a,b,c)," DECONNEXION usb "));
    }
    @Test public void matchesAllWordsAndKeywords(){
        assertEquals(Arrays.asList(c),OfflineHelpSearch.find(Arrays.asList(a,b,c),"5as settings"));
        assertTrue(OfflineHelpSearch.find(Arrays.asList(a,b,c),"usb settings").isEmpty());
        assertTrue(OfflineHelpSearch.find(Arrays.asList(a,b,c),"  ").isEmpty());
    }
}
